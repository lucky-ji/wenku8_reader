// SPDX-License-Identifier: LicenseRef-MITNC-1.0
import { common } from '@kit.AbilityKit';
import { preferences } from '@kit.ArkData';
import { deviceInfo } from '@kit.BasicServicesKit';
import { util } from '@kit.ArkTS';
import { text } from '@kit.ArkGraphics2D';
import { webview } from '@kit.ArkWeb';
import { image } from '@kit.ImageKit';
import wenku8, {
  NativeNovel, NativeChapter, NativeVolume, NativeRequest, NativeResult
} from 'libwenku8_bridge.so';
import { BrowserSession, isLibraryUrl, strLoginUrl } from '../services/BrowserSession';
import { checkLatestRelease, installedAppVersion, strRepositoryUrl, UpdateState } from '../services/UpdateCheck';
import { BookMatch, ChapterBlock, findChapterMatches, literalPattern, nBookSearchLimit, splitChapter } from '../services/ReaderSearch';
import { ReadingNote, exportNotes, nNotesPerBook, nNoteTextLimit, readNotes, writeNotes } from '../services/ReaderNotes';

const vTitles: string[] = ['我的书架', '最近更新', '下载缓存', '我的'];
const vTabs: string[] = ['书架', '最近更新', '下载缓存', '我的'];
const vThemes: string[] = ['明亮', '暗色', '护眼'];
const vLibraryStatuses: SelectOption[] = [
  { value: '全部状态' }, { value: '连载中' }, { value: '已完结' }, { value: '其他或未知' }
];
const vLibraryReading: SelectOption[] = [
  { value: '阅读状态' }, { value: '有阅读记录' }, { value: '最近 7 天' },
  { value: '最近 30 天' }, { value: '无阅读记录' }
];

enum LibraryReading
{
  All,
  History,
  LastWeek,
  LastMonth,
  NoHistory
}

enum ReaderTool
{
  None,
  Contents,
  Search,
  Notes
}

interface ThemePalette
{
  strPage: string;
  strChrome: string;
  strPanel: string;
  strSection: string;
  strOutline: string;
  strControl: string;
  strControlEdge: string;
  strText: string;
  strMuted: string;
  strAccent: string;
  strAccentText: string;
  strSelected: string;
  strSelectedText: string;
  strPaper: string;
}

const vPalettes: ThemePalette[] = [
  {
    strPage: '#E8EEF5', strChrome: '#D7E3F0', strPanel: '#FFFFFF', strSection: '#DCE6F1',
    strOutline: '#ADBED2', strControl: '#E2ECF6', strControlEdge: '#687E9B',
    strText: '#233044', strMuted: '#46566C', strAccent: '#126557', strAccentText: '#FFFFFF',
    strSelected: '#C9DFF8', strSelectedText: '#174578', strPaper: '#FFFFFF'
  },
  {
    strPage: '#101723', strChrome: '#203048', strPanel: '#1E293A', strSection: '#2F4057',
    strOutline: '#576D89', strControl: '#2A3A50', strControlEdge: '#6C86A3',
    strText: '#EEF2F8', strMuted: '#B8C6D9', strAccent: '#7EDCC0', strAccentText: '#102820',
    strSelected: '#365C86', strSelectedText: '#EFF7FF', strPaper: '#29313D'
  },
  {
    strPage: '#E9E0CC', strChrome: '#D9CBA8', strPanel: '#FBF6E8', strSection: '#E5DAC0',
    strOutline: '#A79B7E', strControl: '#ECE2CB', strControlEdge: '#7B6D50',
    strText: '#344035', strMuted: '#4C553F', strAccent: '#426544', strAccentText: '#FFFFFF',
    strSelected: '#D0DFB8', strSelectedText: '#30472B', strPaper: '#FBF6E8'
  }
];

@Extend(Button)
function actionTone(oPalette: ThemePalette, bPrimary: boolean)
{
  .backgroundColor(bPrimary ? oPalette.strAccent : oPalette.strControl)
  .fontColor(bPrimary ? oPalette.strAccentText : oPalette.strText)
  .border({ width: 1, color: bPrimary ? oPalette.strAccent : oPalette.strControlEdge })
  .borderRadius(9)
}

@Extend(Button)
function choiceTone(oPalette: ThemePalette, bSelected: boolean, bNav: boolean)
{
  .backgroundColor(bSelected ? oPalette.strSelected : bNav ? Color.Transparent : oPalette.strControl)
  .fontColor(bSelected ? oPalette.strSelectedText : oPalette.strText)
  .fontWeight(bSelected ? FontWeight.Bold : FontWeight.Normal)
  .border({ width: 1, color: bSelected || !bNav ? oPalette.strControlEdge : Color.Transparent })
  .borderRadius(9)
  .accessibilitySelected(bSelected)
}

@Extend(TextInput)
function fieldTone(oPalette: ThemePalette)
{
  .backgroundColor(oPalette.strPanel)
  .fontColor(oPalette.strText)
  .placeholderColor(oPalette.strMuted)
  .border({ width: 1, color: oPalette.strControlEdge })
  .borderRadius(9)
}

interface ReadingSpot
{
  nId: number;
  nChapter: number;
  nOffset: number;
  strTitle: string;
  strChapter: string;
  nUpdated?: number;
}

interface Bitmap
{
  nId: number;
  oImage: image.PixelMap;
}

class NativeFailure extends Error
{
  code: string = '';
}

@Entry
@Component
struct Index
{
  @State private nSection: number = 0;
  @State private strPage: string = 'library';
  @State private nWidth: number = 0;
  @State private nTheme: number = 0;
  @State private nFont: number = 19;
  @State private strAccount: string = '';
  @State private bLogin: boolean = false;
  @State private bReady: boolean = false;
  @State private bBusy: boolean = false;
  @State private bDownloading: boolean = false;
  @State private strStatus: string = '';
  @State private strDownload: string = '';
  @State private strQuery: string = '';
  @State private strSearch: string = '';
  @State private bShelfList: boolean = false;
  @State private bUpdateList: boolean = true;
  @State private vBooks: NativeNovel[] = [];
  @State private m_bLibraryFiltersOpen: boolean = false;
  @State private m_strLibraryAuthor: string = '';
  @State private m_nLibraryStatus: number = 0;
  @State private m_nLibraryReading: number = LibraryReading.All;
  @State private oBook: NativeNovel | undefined = undefined;
  @State private vVolumes: NativeVolume[] = [];
  @State private vChapters: NativeChapter[] = [];
  @State private strFilter: string = '';
  @State private m_eReaderTool: ReaderTool = ReaderTool.None;
  @State private m_strReaderContentsFilter: string = '';
  @State private m_strReaderContentsStatus: string = '';
  @State private m_strBookQuery: string = '';
  @State private m_strBookSearchStatus: string = '';
  @State private m_bBookSearching: boolean = false;
  @State private m_vBookMatches: BookMatch[] = [];
  @State private m_oReaderMatch: BookMatch | undefined = undefined;
  @State private m_vNotes: ReadingNote[] = [];
  @State private m_strNotesStatus: string = '';
  @State private m_bNotesBusy: boolean = false;
  @State private m_bNotesReady: boolean = false;
  @State private m_bNoteEditing: boolean = false;
  @State private m_bNoteDeletePending: boolean = false;
  @State private m_strNoteDraft: string = '';
  @State private m_oEditingNote: ReadingNote | undefined = undefined;
  @State private nChapter: number = 0;
  @State private vBlocks: ChapterBlock[] = [];
  @State private vBitmaps: Bitmap[] = [];
  @State private vHistory: ReadingSpot[] = [];
  @State private vMarks: ReadingSpot[] = [];
  @State private bLocal: boolean = false;
  @State private strAppVersion: string = '';
  @State private bCheckingUpdate: boolean = false;
  @State private strUpdateStatus: string = '';
  @State private strReleaseUrl: string = '';

  private strStorage: string = '';
  private oPreferences?: preferences.Preferences;
  private nPage: number = 0;
  private nLastPage: number = 0;
  private nOnlineTab: number = 0;
  private nProbeTimer: number = -1;
  private nSaveTimer: number = -1;
  private nReaderGeneration: number = 0;
  private m_nBookSearchGeneration: number = 0;
  private m_oNoteSpot?: ReadingSpot;
  private bProbing: boolean = false;
  private bRestoring: boolean = false;
  private readonly oScroll: Scroller = new Scroller();
  private readonly m_oMatchText: TextController = new TextController();
  private readonly oWeb: webview.WebviewController = new webview.WebviewController();
  private readonly oBrowser: BrowserSession = new BrowserSession(this.oWeb);

  aboutToAppear(): void
  {
    this.initialize();
  }

  aboutToDisappear(): void
  {
    this.saveSpot();
    this.cancelBookSearch();
    clearInterval(this.nProbeTimer);
    clearTimeout(this.nSaveTimer);
    this.oBrowser.invalidate();
  }

  onBackPress(): boolean
  {
    if (this.bLogin || this.strPage !== 'library' || this.strSearch.length > 0 || this.m_bLibraryFiltersOpen)
    {
      this.back();
      return true;
    }
    return false;
  }

  private async initialize(): Promise<void>
  {
    this.strAppVersion = installedAppVersion();
    try
    {
      const oContext = this.getUIContext().getHostContext() as common.UIAbilityContext;
      this.strStorage = oContext.filesDir;
      this.oPreferences = await preferences.getPreferences(oContext, 'wenku8_reader');
      this.bShelfList = await this.oPreferences.get('shelfList', false) as boolean;
      this.bUpdateList = await this.oPreferences.get('updateList', true) as boolean;
      this.nTheme = Number(await this.oPreferences.get('theme', 0));
      this.nFont = Number(await this.oPreferences.get('font', 19));
      this.vHistory = JSON.parse(await this.oPreferences.get('history', '[]') as string) as ReadingSpot[];
      this.vMarks = JSON.parse(await this.oPreferences.get('bookmarks', '[]') as string) as ReadingSpot[];
    }
    catch
    {
      this.strStatus = '暂时无法读取本地设置。';
    }
  }

  private async checkForUpdates(): Promise<void>
  {
    if (this.bCheckingUpdate)
    {
      return;
    }
    this.bCheckingUpdate = true;
    this.strReleaseUrl = '';
    this.strUpdateStatus = '正在检查更新…';

    const oResult = await checkLatestRelease(this.strAppVersion);
    this.bCheckingUpdate = false;
    switch (oResult.nState)
    {
      case UpdateState.Available:
        this.strUpdateStatus = '发现新版本 ' + oResult.strVersion + '。';
        this.strReleaseUrl = oResult.strUrl;
        break;
      case UpdateState.UpToDate:
        this.strUpdateStatus = '没有可用的新版本。';
        break;
      case UpdateState.InvalidRelease:
        this.strUpdateStatus = '无法识别版本信息，请稍后再试。';
        break;
      case UpdateState.NetworkError:
        this.strUpdateStatus = '无法连接 GitHub，请检查网络后重试。';
        break;
    }
  }

  private async openUpdateRelease(): Promise<void>
  {
    if (this.strReleaseUrl.length === 0)
    {
      return;
    }
    try
    {
      const oContext = this.getUIContext().getHostContext() as common.UIAbilityContext;
      await oContext.openLink(this.strReleaseUrl);
    }
    catch
    {
      this.strUpdateStatus = '无法打开 GitHub 发布页，请稍后再试。';
    }
  }

  private async store(strKey: string, oValue: preferences.ValueType): Promise<void>
  {
    const oPreferences = this.oPreferences;
    if (oPreferences)
    {
      try
      {
        await oPreferences.put(strKey, oValue);
        await oPreferences.flush();
      }
      catch
      {
        this.strStatus = '暂时无法保存本地设置。';
      }
    }
  }

  private desktop(): boolean
  {
    return (deviceInfo.deviceType === '2in1' || deviceInfo.deviceType === 'pc') &&
      (this.nWidth === 0 || this.nWidth >= 720);
  }

  private palette(): ThemePalette
  {
    return vPalettes[this.nTheme] ?? vPalettes[0];
  }

  private ink(): string
  {
    return this.palette().strText;
  }

  private muted(): string
  {
    return this.palette().strMuted;
  }

  private accent(): string
  {
    return this.palette().strAccent;
  }

  private online(): boolean
  {
    return this.bReady && this.strAccount.length > 0;
  }

  private request(oInput: NativeRequest, fnProgress?: (nDone: number, nTotal: number) => void): Promise<NativeResult>
  {
    return wenku8.run(oInput, (strUrl: string, strMethod: string, strBody: string, nId: number,
      bFollow: boolean, bAsset: boolean) =>
    {
      this.oBrowser.request(strUrl, strMethod, strBody, nId, bFollow, bAsset);
    }, fnProgress);
  }

  private showLogin(): void
  {
    if (this.bDownloading || this.bBusy)
    {
      return;
    }
    this.bLogin = true;
    this.strStatus = '';
    clearInterval(this.nProbeTimer);
    this.nProbeTimer = setInterval(() => this.probe(), 4500);
    try
    {
      this.oWeb.loadUrl(strLoginUrl);
    }
    catch
    {
      this.strStatus = '网页正在准备，请稍后重试。';
    }
  }

  private closeLogin(): void
  {
    this.bLogin = false;
    clearInterval(this.nProbeTimer);
    this.nProbeTimer = -1;
  }

  private async logout(): Promise<void>
  {
    if (this.bDownloading || this.bBusy)
    {
      return;
    }
    this.strAccount = '';
    this.vBooks = [];
    this.bReady = false;
    try
    {
      await webview.WebCookieManager.clearAllCookies();
      await webview.WebCookieManager.saveCookieAsync();
      this.oWeb.loadUrl(strLoginUrl);
    }
    catch
    {
      this.strStatus = '会话清理失败，请稍后重试。';
    }
  }

  private showFailure(oError: Object, strHint: string): void
  {
    if ((oError as NativeFailure).code === 'authentication')
    {
      this.strAccount = '';
      this.vBooks = [];
      this.nPage = 0;
      this.nLastPage = 0;
      this.strStatus = '登录状态已过期，请从「我的」重新登录。';
    }
    else
    {
      this.strStatus = strHint;
    }
  }

  private async probe(): Promise<void>
  {
    if (!this.bReady || this.bProbing || this.strAccount.length > 0)
    {
      return;
    }
    this.bProbing = true;
    try
    {
      const oResult = await this.request({ operation: 'profile', timeoutMs: 6500 });
      const strName = oResult.username ?? '';
      if (strName.length > 0)
      {
        this.strAccount = strName;
        if (this.bLogin)
        {
          this.closeLogin();
          this.selectTab(this.nOnlineTab);
        }
        else if (this.strPage === 'library' && this.nSection < 2)
        {
          this.loadLibrary(false);
        }
        await webview.WebCookieManager.saveCookieAsync().catch(() => {});
      }
    }
    catch
    {
      // The guest shell can read downloaded books while validation is unavailable.
    }
    finally
    {
      this.bProbing = false;
    }
  }

  private selectTab(nTab: number): void
  {
    if (this.bBusy || this.m_bNotesBusy)
    {
      return;
    }
    this.saveSpot();
    this.closeLogin();
    this.nSection = nTab;
    this.cancelBookSearch();
    ++this.nReaderGeneration;
    this.bRestoring = false;
    this.m_eReaderTool = ReaderTool.None;
    this.m_bLibraryFiltersOpen = false;
    this.clearLibraryFilters();
    this.strPage = 'library';
    this.strQuery = '';
    this.strSearch = '';
    this.strStatus = '';
    this.nPage = 0;
    this.nLastPage = 0;
    this.vBooks = [];
    if (nTab < 2)
    {
      this.nOnlineTab = nTab;
    }
    if (nTab < 3)
    {
      this.loadLibrary(false);
    }
  }

  private search(): void
  {
    if (!this.bBusy && this.online() && this.strQuery.trim().length > 0)
    {
      this.strSearch = this.strQuery.trim();
      this.vBooks = [];
      this.loadLibrary(false);
    }
  }

  private async loadLibrary(bAppend: boolean, bExplicit: boolean = false): Promise<void>
  {
    if (this.bBusy || this.nSection > 2 || (this.nSection < 2 && !this.online()) ||
      (bAppend && (this.nSection !== 1 || this.strSearch.length > 0 || this.nPage >= this.nLastPage ||
        (!bExplicit && this.strStatus.length > 0))))
    {
      return;
    }
    const nPage = bAppend ? this.nPage + 1 : 1;
    this.bBusy = true;
    this.strStatus = '';
    try
    {
      let oResult: NativeResult;
      if (this.nSection === 2)
      {
        oResult = await wenku8.run({ operation: 'listCache', cacheDir: this.strStorage });
      }
      else if (this.strSearch.length > 0)
      {
        oResult = await this.request({ operation: 'search', query: this.strSearch });
      }
      else
      {
        oResult = await this.request({ operation: this.nSection === 0 ? 'shelf' : 'latest', page: nPage });
      }
      const vMerged: NativeNovel[] = bAppend ? this.vBooks.slice() : [];
      const vIds = new Set<number>(vMerged.map((oNovel: NativeNovel) => oNovel.id));
      (oResult.novels ?? []).forEach((oNovel: NativeNovel) =>
      {
        if (!vIds.has(oNovel.id))
        {
          vIds.add(oNovel.id);
          vMerged.push(oNovel);
        }
      });
      this.nLastPage = !bAppend || vMerged.length > this.vBooks.length ? oResult.pages ?? 0 : nPage;
      this.nPage = nPage;
      this.vBooks = vMerged;
    }
    catch (oError)
    {
      this.showFailure(oError, this.nSection === 2 ? '暂时无法读取下载缓存。' : '网络访问失败，请刷新重试。');
    }
    finally
    {
      this.bBusy = false;
    }
  }

  private setList(bList: boolean): void
  {
    if (this.nSection === 0)
    {
      this.bShelfList = bList;
      this.store('shelfList', bList);
    }
    else
    {
      this.bUpdateList = bList;
      this.store('updateList', bList);
    }
  }

  private hasLibraryFilters(): boolean
  {
    return this.m_strLibraryAuthor.trim().length > 0 || this.m_nLibraryStatus !== 0 ||
      this.m_nLibraryReading !== LibraryReading.All;
  }

  private clearLibraryFilters(): void
  {
    this.m_strLibraryAuthor = '';
    this.m_nLibraryStatus = 0;
    this.m_nLibraryReading = LibraryReading.All;
  }

  private libraryStatus(strStatus: string): number
  {
    const strValue = strStatus.trim();
    if (['连载', '连载中', '連載', '連載中'].includes(strValue))
    {
      return 1;
    }
    return ['完成', '已完成', '完结', '已完结', '完結', '已完結', '完本', '已完本', '全本'].includes(strValue) ? 2 : 3;
  }

  private filteredBooks(): NativeNovel[]
  {
    if (!this.hasLibraryFilters())
    {
      return this.vBooks;
    }
    const strAuthor = this.m_strLibraryAuthor.trim().toLowerCase();
    const nDays = this.m_nLibraryReading === LibraryReading.LastWeek ? 7 :
      this.m_nLibraryReading === LibraryReading.LastMonth ? 30 : 0;
    const nNow = Date.now();
    const nEarliest = nNow - nDays * 24 * 60 * 60 * 1000;
    const vRead = new Set<number>(this.vHistory.filter((oSpot: ReadingSpot) =>
      nDays === 0 || (oSpot.nUpdated !== undefined && oSpot.nUpdated >= nEarliest && oSpot.nUpdated <= nNow))
      .map((oSpot: ReadingSpot) => oSpot.nId));
    return this.vBooks.filter((oBook: NativeNovel) =>
      oBook.author.toLowerCase().includes(strAuthor) &&
      (this.m_nLibraryStatus === 0 || this.libraryStatus(oBook.status) === this.m_nLibraryStatus) &&
      (this.m_nLibraryReading === LibraryReading.All ||
        vRead.has(oBook.id) === (this.m_nLibraryReading !== LibraryReading.NoHistory)));
  }

  private async openBook(nId: number, oAnchor?: ReadingSpot): Promise<void>
  {
    if (this.bBusy)
    {
      return;
    }
    this.bBusy = true;
    this.strStatus = '';
    let bOpened = false;
    try
    {
      let oResult: NativeResult;
      try
      {
        oResult = await wenku8.run({ operation: 'cachedBook', id: nId, cacheDir: this.strStorage });
        this.bLocal = true;
      }
      catch
      {
        if (!this.online())
        {
          this.strStatus = '这本书尚无可读缓存，请从「我的」登录后阅读。';
          return;
        }
        oResult = await this.request({ operation: 'book', id: nId });
        this.bLocal = false;
      }
      if (oResult.novel)
      {
        this.oBook = oResult.novel;
        this.vVolumes = oResult.volumes ?? [];
        let vChapters: NativeChapter[] = [];
        this.vVolumes.forEach((oVolume: NativeVolume) =>
        {
          vChapters = vChapters.concat(oVolume.chapters);
        });
        this.vChapters = vChapters;
        this.strFilter = '';
        this.strPage = 'details';
        bOpened = true;
      }
    }
    catch (oError)
    {
      this.showFailure(oError, '暂时无法打开小说。');
    }
    finally
    {
      this.bBusy = false;
    }
    if (bOpened && oAnchor)
    {
      this.resume(oAnchor);
    }
  }

  private resume(oAnchor?: ReadingSpot): void
  {
    const oSpot = oAnchor ??
      this.vHistory.find((oValue: ReadingSpot) => oValue.nId === this.oBook?.id);
    const nIndex = oSpot ? this.vChapters.findIndex((oChapter: NativeChapter) =>
      oChapter.id === oSpot.nChapter) : -1;
    this.openChapter(nIndex >= 0 ? nIndex : 0, nIndex >= 0 ? oSpot?.nOffset ?? 0 : 0);
  }

  private async openChapter(nIndex: number, nOffset: number = 0, oMatch?: BookMatch): Promise<void>
  {
    const oBook = this.oBook;
    if (!oBook || this.bBusy || nIndex < 0 || nIndex >= this.vChapters.length)
    {
      return;
    }
    this.saveSpot();
    const bFromContents = this.m_eReaderTool === ReaderTool.Contents;
    const bFromNotes = this.m_eReaderTool === ReaderTool.Notes;
    const strReaderStatus = this.strStatus;
    this.bBusy = true;
    if (bFromContents)
    {
      this.m_strReaderContentsStatus = '';
    }
    else
    {
      this.strStatus = '';
    }
    try
    {
      const oInput: NativeRequest = {
        operation: this.bLocal ? 'cachedChapter' : 'chapter', cacheDir: this.strStorage,
        id: oBook.id, chapterId: this.vChapters[nIndex].id
      };
      const oResult = this.bLocal ? await wenku8.run(oInput) : await this.request(oInput);
      const nGeneration = ++this.nReaderGeneration;
      this.nChapter = nIndex;
      this.vBlocks = splitChapter(oResult.text ?? '');
      const strBlock = oMatch ? this.vBlocks[oMatch.nBlock]?.strValue : undefined;
      this.m_oReaderMatch = oMatch && strBlock?.slice(oMatch.nStart, oMatch.nStart + oMatch.nLength) ===
        oMatch.strMatched ? oMatch : undefined;
      this.vBitmaps = [];
      this.bRestoring = true;
      this.m_eReaderTool = ReaderTool.None;
      this.strStatus = '';
      this.strPage = 'reader';
      this.restoreChapterPosition(nGeneration, nOffset, 3);
      if (this.bLocal)
      {
        this.loadImages(oBook.id, nGeneration);
      }
    }
    catch (oError)
    {
      this.showFailure(oError, bFromContents ? '暂时无法读取该章，可再次点选重试。' : '本章暂时无法读取，可返回目录重试。');
      if (bFromContents)
      {
        this.m_strReaderContentsStatus = this.strStatus;
        this.strStatus = strReaderStatus;
      }
      else if (oMatch)
      {
        this.m_strBookSearchStatus = this.strStatus;
        this.strStatus = strReaderStatus;
      }
      else if (bFromNotes)
      {
        this.m_strNotesStatus = this.strStatus;
        this.strStatus = strReaderStatus;
      }
    }
    finally
    {
      this.bBusy = false;
    }
  }

  private restoreChapterPosition(nGeneration: number, nOffset: number, nAttempts: number): void
  {
    setTimeout(() =>
    {
      if (this.strPage !== 'reader' || nGeneration !== this.nReaderGeneration)
      {
        return;
      }
      const oMatch = this.m_oReaderMatch;
      let nTarget = nOffset;
      if (oMatch)
      {
        const nMatchTarget = this.matchScrollOffset(oMatch);
        if (nMatchTarget >= 0)
        {
          nTarget = nMatchTarget;
        }
        else if (nAttempts > 0)
        {
          this.restoreChapterPosition(nGeneration, nOffset, nAttempts - 1);
          return;
        }
      }
      this.oScroll.scrollTo({ xOffset: 0, yOffset: nTarget });
      this.bRestoring = false;
      this.saveSpot();
    }, 150);
  }

  private matchScrollOffset(oMatch: BookMatch): number
  {
    try
    {
      const oContext = this.getUIContext();
      const oUtils = oContext.getComponentUtils();
      const oTarget = oUtils.getRectangleById('reader-match');
      const oViewport = oUtils.getRectangleById('reader-scroll');
      if (oTarget.size.height > 0 && oViewport.size.height > 0)
      {
        const vRects = this.m_oMatchText.getLayoutManager().getRectsForRange({ start: oMatch.nStart,
          end: oMatch.nStart + oMatch.nLength }, text.RectWidthStyle.TIGHT, text.RectHeightStyle.TIGHT);
        const nY = oTarget.windowOffset.y - oViewport.windowOffset.y + (vRects[0]?.rect.top ?? 0);
        return Math.max(0, this.oScroll.currentOffset().yOffset + oContext.px2vp(nY) - 12);
      }
    }
    catch
    {
      // The matching element may not have reached the first layout pass.
    }
    return -1;
  }

  private async loadImages(nId: number, nGeneration: number): Promise<void>
  {
    for (const oBlock of this.vBlocks)
    {
      if (!oBlock.bImage)
      {
        continue;
      }
      try
      {
        const oResult = await wenku8.run({
          operation: 'cachedImage', id: nId, url: oBlock.strValue, cacheDir: this.strStorage
        });
        if (oResult.bytes && nGeneration === this.nReaderGeneration)
        {
          const oSource = image.createImageSource(oResult.bytes);
          try
          {
            const oInfo = await oSource.getImageInfo();
            const nScale = Math.min(1, 900 / Math.max(oInfo.size.width, oInfo.size.height));
            const oBitmap = await oSource.createPixelMap({ desiredSize: {
              width: Math.max(1, Math.round(oInfo.size.width * nScale)),
              height: Math.max(1, Math.round(oInfo.size.height * nScale))
            } });
            if (nGeneration === this.nReaderGeneration && this.strPage === 'reader')
            {
              this.vBitmaps = this.vBitmaps.concat([{ nId: oBlock.nId, oImage: oBitmap }]);
            }
            else
            {
              await oBitmap.release();
            }
          }
          finally
          {
            await oSource.release();
          }
        }
      }
      catch
      {
        // A missing illustration does not prevent text reading.
      }
      if (nGeneration !== this.nReaderGeneration || this.strPage !== 'reader')
      {
        return;
      }
    }
  }

  private getSpot(): ReadingSpot | undefined
  {
    const oBook = this.oBook;
    const oChapter = this.vChapters[this.nChapter];
    if (this.strPage !== 'reader' || this.bRestoring || !oBook || !oChapter)
    {
      return undefined;
    }
    return { nId: oBook.id, nChapter: oChapter.id, nOffset: Math.max(0, this.oScroll.currentOffset().yOffset),
      strTitle: oBook.title, strChapter: oChapter.title };
  }

  private saveSpot(): void
  {
    const oSpot = this.getSpot();
    if (oSpot)
    {
      oSpot.nUpdated = Date.now();
      this.vHistory = [oSpot].concat(this.vHistory.filter((oOld: ReadingSpot) => oOld.nId !== oSpot.nId))
        .slice(0, 100);
      this.store('history', JSON.stringify(this.vHistory));
    }
  }

  private bookmark(): void
  {
    const oSpot = this.getSpot();
    if (oSpot)
    {
      this.vMarks = [oSpot].concat(this.vMarks).slice(0, 100);
      this.store('bookmarks', JSON.stringify(this.vMarks));
      this.strStatus = '已添加书签。';
    }
  }

  private async download(): Promise<void>
  {
    const oBook = this.oBook;
    if (!oBook || this.bDownloading || !this.online())
    {
      return;
    }
    this.bDownloading = true;
    this.strDownload = '正在缓存「' + oBook.title + '」';
    try
    {
      await this.request({ operation: 'download', cacheDir: this.strStorage, id: oBook.id,
        account: this.strAccount, includeImages: true }, (nDone: number, nTotal: number) =>
      {
        this.strDownload = '缓存进度 ' + nDone.toString() + ' / ' + nTotal.toString();
      });
      this.strDownload = '已缓存「' + oBook.title + '」';
      if (this.strPage === 'library' && this.nSection === 2)
      {
        this.loadLibrary(false);
      }
    }
    catch
    {
      this.strDownload = '缓存暂未完成，重新开始可继续已有进度。';
    }
    finally
    {
      this.bDownloading = false;
    }
  }

  private async addShelf(): Promise<void>
  {
    const oBook = this.oBook;
    if (!oBook || this.bBusy || !this.online())
    {
      return;
    }
    this.bBusy = true;
    try
    {
      await this.request({ operation: 'addToShelf', id: oBook.id, account: this.strAccount });
      this.strStatus = '已加入书架。';
    }
    catch (oError)
    {
      this.showFailure(oError, '加入书架失败，请稍后重试。');
    }
    finally
    {
      this.bBusy = false;
    }
  }

  private back(): void
  {
    if (this.bLogin)
    {
      this.closeLogin();
    }
    else if (!this.bBusy && !this.m_bNotesBusy)
    {
      if (this.m_eReaderTool !== ReaderTool.None)
      {
        if (this.m_eReaderTool === ReaderTool.Notes && this.m_bNoteEditing)
        {
          this.closeNoteEditor();
          return;
        }
        this.cancelBookSearch();
        this.m_eReaderTool = ReaderTool.None;
        return;
      }
      if (this.strPage === 'library' && this.m_bLibraryFiltersOpen)
      {
        this.m_bLibraryFiltersOpen = false;
        return;
      }
      this.saveSpot();
      this.strStatus = '';
      if (this.strPage === 'reader')
      {
        ++this.nReaderGeneration;
        this.bRestoring = false;
        this.vBitmaps = [];
        this.strPage = 'details';
      }
      else if (this.strPage === 'details')
      {
        this.strPage = 'library';
      }
      else if (this.strSearch.length > 0)
      {
        this.selectTab(this.nSection);
      }
    }
  }

  private coverUrl(nId: number): string
  {
    return 'https://img.wenku8.com/image/' + Math.floor(nId / 1000).toString() +
      '/' + nId.toString() + '/' + nId.toString() + 's.jpg';
  }

  private columns(): string
  {
    const nContent = this.desktop() ? this.nWidth - 218 : this.nWidth;
    return '1fr '.repeat(Math.max(2, Math.min(5, Math.floor(nContent / 170)))).trim();
  }

  private showReaderContents(): void
  {
    if (this.bBusy || this.bRestoring)
    {
      return;
    }
    clearTimeout(this.nSaveTimer);
    this.saveSpot();
    this.m_strReaderContentsFilter = '';
    this.m_strReaderContentsStatus = '';
    this.m_eReaderTool = ReaderTool.Contents;
  }

  private showBookSearch(): void
  {
    if (this.bBusy || this.bRestoring)
    {
      return;
    }
    clearTimeout(this.nSaveTimer);
    this.saveSpot();
    this.m_strBookQuery = '';
    this.m_vBookMatches = [];
    this.m_strBookSearchStatus = this.bLocal ? '搜索已下载章节的正文。' : '请先为这本小说下载缓存。';
    this.m_eReaderTool = ReaderTool.Search;
  }

  private cancelBookSearch(): void
  {
    ++this.m_nBookSearchGeneration;
    this.m_bBookSearching = false;
  }

  private async searchBook(): Promise<void>
  {
    const oBook = this.oBook;
    const strQuery = this.m_strBookQuery.trim();
    if (!oBook || !this.bLocal || this.bBusy || this.m_bBookSearching || strQuery.length === 0)
    {
      return;
    }
    this.m_bBookSearching = true;
    this.m_vBookMatches = [];
    this.m_strBookSearchStatus = '正在搜索已下载的章节…';
    const oPattern = literalPattern(strQuery);
    const nGeneration = ++this.m_nBookSearchGeneration;
    const vMatches: BookMatch[] = [];
    const vChapters = this.vChapters.slice();
    let nVisited = 0;
    let nReadable = 0;
    for (const oChapter of vChapters)
    {
      try
      {
        const oResult = await wenku8.run({ operation: 'cachedChapter', cacheDir: this.strStorage,
          id: oBook.id, chapterId: oChapter.id });
        if (nGeneration !== this.m_nBookSearchGeneration)
        {
          return;
        }
        if (oResult.text !== undefined)
        {
          ++nReadable;
          const vChapterMatches = findChapterMatches(splitChapter(oResult.text), oChapter.id, oChapter.title,
            oPattern, nBookSearchLimit - vMatches.length);
          vMatches.push(...vChapterMatches);
        }
      }
      catch
      {
        // An unreadable chapter does not prevent searching the other local chapters.
      }
      if (nGeneration !== this.m_nBookSearchGeneration)
      {
        return;
      }
      ++nVisited;
      if (nVisited % 8 === 0)
      {
        this.m_strBookSearchStatus = '已检查 ' + nVisited.toString() + ' / ' + vChapters.length.toString() + ' 章';
      }
      if (vMatches.length >= nBookSearchLimit)
      {
        break;
      }
    }
    this.m_bBookSearching = false;
    this.m_vBookMatches = vMatches;
    const strResult = nReadable === 0 ? '没有可搜索的章节' :
      vMatches.length >= nBookSearchLimit ? '显示前 ' + nBookSearchLimit.toString() + ' 条结果' :
      vMatches.length === 0 ? '未找到匹配内容' : vMatches.length.toString() + ' 条结果';
    this.m_strBookSearchStatus = strResult + ' · 已搜索 ' + nReadable.toString() + ' / ' +
      vChapters.length.toString() + ' 章';
  }

  private openBookMatch(oMatch: BookMatch): void
  {
    const nIndex = this.vChapters.findIndex((oChapter: NativeChapter) => oChapter.id === oMatch.nChapter);
    this.openChapter(nIndex, 0, oMatch);
  }

  private isMatchingBlock(oBlock: ChapterBlock): boolean
  {
    return this.m_oReaderMatch !== undefined && this.m_oReaderMatch.nBlock === oBlock.nId;
  }

  private async showNotes(): Promise<void>
  {
    const oSpot = this.getSpot();
    if (!oSpot || this.bBusy || this.m_bNotesBusy)
    {
      return;
    }
    clearTimeout(this.nSaveTimer);
    this.saveSpot();
    this.m_oNoteSpot = oSpot;
    this.m_vNotes = [];
    this.m_bNotesReady = false;
    this.closeNoteEditor();
    this.m_strNotesStatus = '正在读取本书笔记…';
    this.m_eReaderTool = ReaderTool.Notes;
    this.m_bNotesBusy = true;
    try
    {
      this.m_vNotes = await readNotes(this.strStorage, oSpot.nId);
      this.m_bNotesReady = true;
      this.m_strNotesStatus = this.m_vNotes.length === 0 ? '本书还没有阅读笔记。' : '';
    }
    catch
    {
      this.m_strNotesStatus = '暂时无法读取笔记。返回正文后可重新打开。';
    }
    finally
    {
      this.m_bNotesBusy = false;
    }
  }

  private editNote(oNote?: ReadingNote): void
  {
    this.m_strNotesStatus = '';
    this.m_oEditingNote = oNote;
    this.m_strNoteDraft = oNote?.strText ?? '';
    this.m_bNoteDeletePending = false;
    this.m_bNoteEditing = true;
  }

  private closeNoteEditor(): void
  {
    this.m_bNoteEditing = false;
    this.m_bNoteDeletePending = false;
    this.m_oEditingNote = undefined;
    this.m_strNoteDraft = '';
    this.m_strNotesStatus = '';
  }

  private async saveNote(): Promise<void>
  {
    const oSpot = this.m_oNoteSpot;
    const oOriginal = this.m_oEditingNote;
    const strText = this.m_strNoteDraft.trim();
    if (!oSpot || !this.m_bNotesReady || this.m_bNotesBusy || strText.length === 0 ||
      (!oOriginal && this.m_vNotes.length >= nNotesPerBook))
    {
      return;
    }
    const oNote: ReadingNote = {
      strId: oOriginal?.strId ?? util.generateRandomUUID(),
      nChapter: oOriginal?.nChapter ?? oSpot.nChapter,
      nOffset: oOriginal?.nOffset ?? oSpot.nOffset,
      strChapter: oOriginal?.strChapter ?? oSpot.strChapter,
      strText: strText,
      nUpdated: Date.now()
    };
    const vNext = [oNote].concat(this.m_vNotes.filter((oEntry: ReadingNote) => oEntry.strId !== oNote.strId));
    await this.persistNotes(oSpot.nId, vNext, '笔记已保存。');
  }

  private async deleteNote(): Promise<void>
  {
    const oNote = this.m_oEditingNote;
    const oSpot = this.m_oNoteSpot;
    if (!oNote || !oSpot || this.m_bNotesBusy)
    {
      return;
    }
    if (!this.m_bNoteDeletePending)
    {
      this.m_bNoteDeletePending = true;
      return;
    }
    const vNext = this.m_vNotes.filter((oEntry: ReadingNote) => oEntry.strId !== oNote.strId);
    await this.persistNotes(oSpot.nId, vNext, '笔记已删除。');
  }

  private async persistNotes(nBook: number, vNotes: ReadingNote[], strSuccess: string): Promise<void>
  {
    this.m_bNotesBusy = true;
    try
    {
      await writeNotes(this.strStorage, nBook, vNotes);
      this.m_vNotes = vNotes;
      this.closeNoteEditor();
      this.m_strNotesStatus = strSuccess;
    }
    catch
    {
      this.m_strNotesStatus = '暂时无法保存笔记，请重试。';
    }
    finally
    {
      this.m_bNotesBusy = false;
    }
  }

  private openNote(oNote: ReadingNote): void
  {
    const nIndex = this.vChapters.findIndex((oChapter: NativeChapter) => oChapter.id === oNote.nChapter);
    if (nIndex < 0)
    {
      this.m_strNotesStatus = '目录中找不到笔记对应的章节。';
      return;
    }
    this.openChapter(nIndex, oNote.nOffset);
  }

  private async exportBookNotes(): Promise<void>
  {
    const oSpot = this.m_oNoteSpot;
    if (!oSpot || this.m_bNotesBusy || this.m_vNotes.length === 0)
    {
      return;
    }
    this.m_bNotesBusy = true;
    try
    {
      const oContext = this.getUIContext().getHostContext() as common.UIAbilityContext;
      const bExported = await exportNotes(oContext, oSpot.nId, oSpot.strTitle, this.m_vNotes);
      this.m_strNotesStatus = bExported ? '本书笔记已导出。' : '';
    }
    catch
    {
      this.m_strNotesStatus = '暂时无法导出笔记，请重试。';
    }
    finally
    {
      this.m_bNotesBusy = false;
    }
  }

  private selectChapter(oChapter: NativeChapter, bReader: boolean): void
  {
    const nIndex = this.vChapters.findIndex((oEntry: NativeChapter) => oEntry.id === oChapter.id);
    if (bReader && nIndex === this.nChapter)
    {
      this.back();
    }
    else
    {
      this.openChapter(nIndex);
    }
  }

  private contentsStartIndex(): number
  {
    const nChapterId = this.vChapters[this.nChapter]?.id;
    let nRow = 0;
    for (const oVolume of this.vVolumes)
    {
      const nChapter = oVolume.chapters.findIndex((oChapter: NativeChapter) => oChapter.id === nChapterId);
      if (nChapter >= 0)
      {
        return nRow + 1 + nChapter;
      }
      nRow += oVolume.chapters.length > 0 ? 1 + oVolume.chapters.length : 0;
    }
    return 0;
  }

  private isCurrentChapter(oChapter: NativeChapter): boolean
  {
    return oChapter.id === this.vChapters[this.nChapter]?.id;
  }

  private matches(oVolume: NativeVolume, oChapter: NativeChapter, bReader: boolean): boolean
  {
    const strFilter = (bReader ? this.m_strReaderContentsFilter : this.strFilter).trim().toLowerCase();
    return strFilter.length === 0 || oVolume.title.toLowerCase().includes(strFilter) ||
      oChapter.title.toLowerCase().includes(strFilter);
  }

  @Builder
  private nav(bDesktop: boolean)
  {
    if (bDesktop)
    {
      Column({ space: 8 })
      {
        Text('轻小说文库').fontSize(22).fontWeight(FontWeight.Bold).fontColor(this.ink())
          .width('100%').padding({ left: 8, bottom: 17 });
        ForEach(vTitles, (strLabel: string, nTab: number) =>
        {
          Button(strLabel, { type: ButtonType.Normal }).width('100%').height(45)
            .choiceTone(this.palette(), this.nSection === nTab, true)
            .onClick(() => this.selectTab(nTab));
        }, (strLabel: string) => strLabel);
        Blank();
      }.width(218).height('100%').padding(16).backgroundColor(this.palette().strChrome)
        .border({ width: { right: 1 }, color: this.palette().strOutline });
    }
    else
    {
      Row({ space: 4 })
      {
        ForEach(vTabs, (strLabel: string, nTab: number) =>
        {
          Button(strLabel, { type: ButtonType.Normal }).height(48).layoutWeight(1).fontSize(13)
            .choiceTone(this.palette(), this.nSection === nTab, true)
            .onClick(() => this.selectTab(nTab));
        }, (strLabel: string) => strLabel);
      }.width('100%').padding(6).backgroundColor(this.palette().strChrome)
        .border({ width: { top: 1 }, color: this.palette().strOutline });
    }
  }

  @Builder
  private metadata(oNovel: NativeNovel)
  {
    if (oNovel.author.length > 0)
    {
      Text(oNovel.author).fontSize(13).fontColor(this.muted()).maxLines(1)
        .textOverflow({ overflow: TextOverflow.Ellipsis });
    }
    if (oNovel.status.length > 0)
    {
      Text(oNovel.status).fontSize(12).fontColor(this.accent()).backgroundColor(this.palette().strSection)
        .padding({ left: 7, right: 7, top: 3, bottom: 3 }).borderRadius(6);
    }
  }

  @Builder
  private cover(oNovel: NativeNovel, bGrid: boolean)
  {
    Stack()
    {
      Text('书').fontSize(24).fontColor(this.muted());
      if (this.online() && this.nSection < 2)
      {
        Image(this.coverUrl(oNovel.id)).width('100%').height('100%').objectFit(ImageFit.Cover);
      }
    }.width(bGrid ? '100%' : 62).height(bGrid ? 143 : 83)
      .backgroundColor(this.palette().strSection).clip(true).borderRadius(8);
  }

  @Builder
  private card(oNovel: NativeNovel, bGrid: boolean)
  {
    if (bGrid)
    {
      Column({ space: 6 })
      {
        this.cover(oNovel, true);
        Text(oNovel.title).fontSize(15).fontColor(this.ink()).fontWeight(FontWeight.Medium).maxLines(2)
          .width('100%').textOverflow({ overflow: TextOverflow.Ellipsis });
        this.metadata(oNovel);
        Blank();
      }.alignItems(HorizontalAlign.Start).width('100%').height(240).padding(9).borderRadius(12)
        .backgroundColor(this.palette().strPanel).border({ width: 1, color: this.palette().strOutline })
        .hoverEffect(HoverEffect.Highlight).onClick(() => this.openBook(oNovel.id));
    }
    else
    {
      Row({ space: 13 })
      {
        this.cover(oNovel, false);
        Column({ space: 5 })
        {
          Text(oNovel.title).fontSize(16).fontWeight(FontWeight.Medium).fontColor(this.ink()).maxLines(2)
            .textOverflow({ overflow: TextOverflow.Ellipsis });
          this.metadata(oNovel);
        }.alignItems(HorizontalAlign.Start).layoutWeight(1);
      }.width('100%').padding(9).borderRadius(11).backgroundColor(this.palette().strPanel)
        .border({ width: 1, color: this.palette().strOutline }).hoverEffect(HoverEffect.Highlight)
        .onClick(() => this.openBook(oNovel.id));
    }
  }

  @Builder
  private libraryFilters()
  {
    Column({ space: 8 })
    {
      TextInput({ text: this.m_strLibraryAuthor, placeholder: '筛选已加载书目的作者' })
        .maxLength(80).fieldTone(this.palette()).width('100%').enabled(!this.bBusy)
        .onChange((strAuthor: string) => { this.m_strLibraryAuthor = strAuthor; });
      Row({ space: 6 })
      {
        Select(vLibraryStatuses).selected(this.m_nLibraryStatus).value(vLibraryStatuses[this.m_nLibraryStatus].value)
          .fontColor(this.ink()).backgroundColor(this.palette().strControl)
          .optionBgColor(this.palette().strPanel).optionFontColor(this.ink())
          .layoutWeight(1).enabled(!this.bBusy).onSelect((nIndex: number) => { this.m_nLibraryStatus = nIndex; });
        Select(vLibraryReading).selected(this.m_nLibraryReading).value(vLibraryReading[this.m_nLibraryReading].value)
          .fontColor(this.ink()).backgroundColor(this.palette().strControl)
          .optionBgColor(this.palette().strPanel).optionFontColor(this.ink())
          .layoutWeight(1).enabled(!this.bBusy).onSelect((nIndex: number) => { this.m_nLibraryReading = nIndex; });
        Button('清除').actionTone(this.palette(), false).enabled(!this.bBusy && this.hasLibraryFilters())
          .onClick(() => this.clearLibraryFilters());
      }.width('100%');
    }.width('100%').padding(9).backgroundColor(this.palette().strPanel).borderRadius(10)
      .border({ width: 1, color: this.palette().strOutline });
  }

  @Builder
  private library()
  {
    Column({ space: 10 })
    {
      Text(this.strSearch.length > 0 ? '搜索结果' : vTitles[this.nSection])
        .fontSize(this.desktop() ? 27 : 22).fontWeight(FontWeight.Bold).fontColor(this.ink()).width('100%');
      if (this.nSection < 2 && !this.online())
      {
        Column({ space: 12 })
        {
          Text(this.nSection === 0 ? '登录后查看书架' : '登录后查看最近更新')
            .fontSize(19).fontWeight(FontWeight.Medium).fontColor(this.ink());
          Text('已下载的小说可以离线续读。').fontSize(14).fontColor(this.muted());
          Button('前往我的').actionTone(this.palette(), true).onClick(() => this.selectTab(3));
          Button('打开下载缓存').actionTone(this.palette(), false).onClick(() => this.selectTab(2));
        }.alignItems(HorizontalAlign.Start).width('100%').padding(18)
          .borderRadius(14).backgroundColor(this.palette().strPanel)
          .border({ width: 1, color: this.palette().strOutline });
        Blank();
      }
      else
      {
        if (this.nSection < 2)
        {
          Row({ space: 7 })
          {
            TextInput({ text: this.strQuery, placeholder: '搜索书名' }).layoutWeight(1).fieldTone(this.palette())
              .onChange((strValue: string) => { this.strQuery = strValue; })
              .onSubmit(() => this.search());
            Button('搜索').actionTone(this.palette(), true).enabled(!this.bBusy).onClick(() => this.search());
          }.width('100%');
        }
        Row({ space: 6 })
        {
          Text(this.bBusy ? '正在加载…' : this.hasLibraryFilters() ?
            this.filteredBooks().length.toString() + ' / ' + this.vBooks.length.toString() + ' 本' :
            this.vBooks.length.toString() + ' 本小说')
            .fontSize(13).fontColor(this.muted()).layoutWeight(1);
          if (this.nSection < 2 && this.strSearch.length === 0)
          {
            Button('平铺').choiceTone(this.palette(), !(this.nSection === 0 ? this.bShelfList : this.bUpdateList), false)
              .enabled(!this.bBusy).onClick(() => this.setList(false));
            Button('列表').choiceTone(this.palette(), this.nSection === 0 ? this.bShelfList : this.bUpdateList, false)
              .enabled(!this.bBusy).onClick(() => this.setList(true));
          }
          if (this.strSearch.length > 0)
          {
            Button('退出搜索').actionTone(this.palette(), false).enabled(!this.bBusy)
              .onClick(() => this.selectTab(this.nSection));
          }
          Button('筛选').choiceTone(this.palette(), this.m_bLibraryFiltersOpen || this.hasLibraryFilters(), false)
            .enabled(!this.bBusy).onClick(() => { this.m_bLibraryFiltersOpen = !this.m_bLibraryFiltersOpen; });
          Button('刷新').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.loadLibrary(false));
        }.width('100%');
        if (this.m_bLibraryFiltersOpen)
        {
          this.libraryFilters();
        }
        if (!this.bBusy && this.filteredBooks().length === 0)
        {
          Text(this.hasLibraryFilters() ? '已加载的小说中没有匹配项。' :
            this.nSection === 2 ? '还没有已下载的小说。' : '暂无可显示的小说。')
            .fontColor(this.muted()).padding(11);
        }
        if (this.nSection < 2 && this.strSearch.length === 0 &&
          !(this.nSection === 0 ? this.bShelfList : this.bUpdateList))
        {
          Grid()
          {
            ForEach(this.filteredBooks(), (oNovel: NativeNovel) =>
            {
              GridItem() { this.card(oNovel, true); }
            }, (oNovel: NativeNovel) => oNovel.id.toString());
          }.columnsTemplate(this.columns()).columnsGap(9).rowsGap(9).width('100%').layoutWeight(1)
            .onReachEnd(() => { if (!this.hasLibraryFilters()) { this.loadLibrary(true); } });
        }
        else
        {
          List({ space: 7 })
          {
            ForEach(this.filteredBooks(), (oNovel: NativeNovel) =>
            {
              ListItem() { this.card(oNovel, false); }
            }, (oNovel: NativeNovel) => oNovel.id.toString());
          }.width('100%').layoutWeight(1).onReachEnd(() => { if (!this.hasLibraryFilters()) { this.loadLibrary(true); } });
        }
        if (this.hasLibraryFilters() && this.nSection === 1 && this.strSearch.length === 0 && this.nPage < this.nLastPage)
        {
          Button('加载下一页').actionTone(this.palette(), false).height(44).enabled(!this.bBusy)
            .onClick(() => this.loadLibrary(true, true));
        }
      }
    }.width('100%').height('100%');
  }

  @Builder
  private details()
  {
    Column({ space: 9 })
    {
      Row({ space: 8 })
      {
        Button('返回').actionTone(this.palette(), false).onClick(() => this.back());
        Text(this.oBook?.title ?? '小说详情').fontSize(20).fontWeight(FontWeight.Bold)
          .fontColor(this.ink()).maxLines(2).textOverflow({ overflow: TextOverflow.Ellipsis }).layoutWeight(1);
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
      if (this.oBook)
      {
        Column({ space: 7 })
        {
          Row({ space: 9 })
          {
            this.metadata(this.oBook);
            if (this.bLocal)
            {
              Text('已缓存').fontSize(13).fontColor(this.accent());
            }
          }.width('100%');
          if (this.oBook.intro.length > 0)
          {
            Text(this.oBook.intro).fontColor(this.muted()).fontSize(14).maxLines(3)
              .width('100%').textOverflow({ overflow: TextOverflow.Ellipsis });
          }
        }.width('100%').padding(9).backgroundColor(this.palette().strPanel).borderRadius(10)
          .border({ width: 1, color: this.palette().strOutline });
      }
      Row({ space: 7 })
      {
        Button('开始／继续').actionTone(this.palette(), true)
          .enabled(!this.bBusy && this.vChapters.length > 0).onClick(() => this.resume());
        if (this.online())
        {
          Button('加入书架').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.addShelf());
          if (!this.bLocal)
          {
            Button('下载缓存').actionTone(this.palette(), false).enabled(!this.bDownloading)
              .onClick(() => this.download());
          }
        }
      }.width('100%');
      Row({ space: 7 })
      {
        TextInput({ text: this.strFilter, placeholder: '筛选卷名或章名' }).layoutWeight(1).fieldTone(this.palette())
          .onChange((strValue: string) => { this.strFilter = strValue; });
        Button('全书搜索').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.showBookSearch());
      }.width('100%');
      this.contentsList(false);
    }.width('100%').height('100%');
  }

  @Builder
  private contentsList(bReader: boolean)
  {
    if (this.vVolumes.some((oVolume: NativeVolume) =>
      oVolume.chapters.some((oChapter: NativeChapter) => this.matches(oVolume, oChapter, bReader))))
    {
      List({ space: 5, initialIndex: bReader ? this.contentsStartIndex() : 0 })
      {
        ForEach(this.vVolumes, (oVolume: NativeVolume, nVolume: number) =>
        {
          if (oVolume.chapters.some((oChapter: NativeChapter) => this.matches(oVolume, oChapter, bReader)))
          {
            ListItem()
            {
              Text(oVolume.title).fontSize(16).fontWeight(FontWeight.Bold).fontColor(this.ink())
                .width('100%').padding(9).backgroundColor(this.palette().strSection).borderRadius(7);
            }
            ForEach(oVolume.chapters.filter(
              (oChapter: NativeChapter) => this.matches(oVolume, oChapter, bReader)), (oChapter: NativeChapter) =>
              {
                ListItem()
                {
                  Button({ type: ButtonType.Normal })
                  {
                    Row({ space: 8 })
                    {
                      Text(oChapter.title).fontSize(15)
                        .fontColor(bReader && this.isCurrentChapter(oChapter) ?
                          this.palette().strSelectedText : this.ink()).layoutWeight(1)
                        .maxLines(2).textOverflow({ overflow: TextOverflow.Ellipsis });
                      if (bReader && this.isCurrentChapter(oChapter))
                      {
                        Text('当前').fontSize(12).fontWeight(FontWeight.Bold).fontColor(this.palette().strSelectedText);
                      }
                    }.width('100%').padding({ left: 11, right: 11, top: 9, bottom: 9 });
                  }.width('100%').constraintSize({ minHeight: 48 }).borderRadius(8)
                    .backgroundColor(bReader && this.isCurrentChapter(oChapter) ?
                      this.palette().strSelected : this.palette().strPanel)
                    .border({ width: 1, color: bReader && this.isCurrentChapter(oChapter) ?
                      this.palette().strControlEdge : this.palette().strOutline })
                    .accessibilitySelected(bReader && this.isCurrentChapter(oChapter))
                    .enabled(!this.bBusy).onClick(() => this.selectChapter(oChapter, bReader));
                }
              }, (oChapter: NativeChapter) => nVolume.toString() + '/' + oChapter.id.toString());
          }
        }, (oVolume: NativeVolume, nVolume: number) => oVolume.id.toString() + '/' + nVolume.toString());
      }.width('100%').layoutWeight(1);
    }
    else
    {
      Text('没有匹配的章节').fontSize(14).fontColor(this.muted()).width('100%').padding(11);
      Blank();
    }
  }

  @Builder
  private readerContents()
  {
    Column({ space: 9 })
    {
      Row({ space: 8 })
      {
        Button('返回正文').height(this.desktop() ? 40 : 48).actionTone(this.palette(), false)
          .enabled(!this.bBusy).onClick(() => this.back());
        Column({ space: 2 })
        {
          Text('目录').fontSize(20).fontWeight(FontWeight.Bold).fontColor(this.ink());
          Text(this.oBook?.title ?? '').fontSize(14).fontColor(this.muted()).width('100%').maxLines(1)
            .textOverflow({ overflow: TextOverflow.Ellipsis });
        }.layoutWeight(1).alignItems(HorizontalAlign.Start);
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
      Text('当前 · ' + (this.vChapters[this.nChapter]?.title ?? ''))
        .fontSize(14).fontColor(this.palette().strSelectedText).width('100%').maxLines(2)
        .padding(8).backgroundColor(this.palette().strSelected).borderRadius(8)
        .textOverflow({ overflow: TextOverflow.Ellipsis });
      TextInput({ text: this.m_strReaderContentsFilter, placeholder: '筛选卷名或章名' }).width('100%')
        .fieldTone(this.palette()).enabled(!this.bBusy)
        .onChange((strValue: string) => { this.m_strReaderContentsFilter = strValue; });
      if (this.bBusy || this.m_strReaderContentsStatus.length > 0)
      {
        Text(this.bBusy ? '正在加载章节…' : this.m_strReaderContentsStatus)
          .fontSize(13).fontColor(this.muted()).width('100%');
      }
      this.contentsList(true);
    }.width('100%').height('100%').backgroundColor(this.palette().strPage);
  }

  @Builder
  private readerSearch()
  {
    Column({ space: 9 })
    {
      Row({ space: 8 })
      {
        Button(this.strPage === 'reader' ? '返回正文' : '返回详情').height(this.desktop() ? 40 : 48)
          .actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.back());
        Column({ space: 2 })
        {
          Text('全书搜索').fontSize(20).fontWeight(FontWeight.Bold).fontColor(this.ink());
          Text(this.oBook?.title ?? '').fontSize(14).fontColor(this.muted()).width('100%').maxLines(1)
            .textOverflow({ overflow: TextOverflow.Ellipsis });
        }.layoutWeight(1).alignItems(HorizontalAlign.Start);
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
      if (this.bLocal)
      {
        Row({ space: 6 })
        {
          TextInput({ text: this.m_strBookQuery, placeholder: '输入要查找的正文' }).maxLength(120).layoutWeight(1)
            .fieldTone(this.palette()).enabled(!this.bBusy && !this.m_bBookSearching)
            .onChange((strValue: string) =>
            {
              if (this.m_strBookQuery !== strValue)
              {
                this.m_strBookQuery = strValue;
                this.m_vBookMatches = [];
                this.m_strBookSearchStatus = '搜索已下载章节的正文。';
              }
            })
            .onSubmit(() => this.searchBook());
          if (this.m_bBookSearching)
          {
            Button('取消').actionTone(this.palette(), false).onClick(() =>
            {
              this.cancelBookSearch();
              this.m_strBookSearchStatus = '搜索已取消。';
            });
          }
          else
          {
            Button('搜索').actionTone(this.palette(), true).enabled(!this.bBusy && this.m_strBookQuery.trim().length > 0)
              .onClick(() => this.searchBook());
          }
        }.width('100%');
      }
      Text(this.bBusy ? '正在定位章节…' : this.m_strBookSearchStatus).fontSize(14).fontColor(this.muted()).width('100%');
      List({ space: 6 })
      {
        ForEach(this.m_vBookMatches, (oMatch: BookMatch) =>
        {
          ListItem()
          {
            Button({ type: ButtonType.Normal })
            {
              Column({ space: 4 })
              {
                Text(oMatch.strChapter).fontSize(15).fontWeight(FontWeight.Bold).fontColor(this.ink()).width('100%')
                  .maxLines(1).textOverflow({ overflow: TextOverflow.Ellipsis });
                Text(oMatch.strSnippet).fontSize(13).fontColor(this.muted()).width('100%')
                  .maxLines(3).textOverflow({ overflow: TextOverflow.Ellipsis });
              }.width('100%').padding(9).alignItems(HorizontalAlign.Start);
            }.width('100%').constraintSize({ minHeight: 52 }).borderRadius(8).backgroundColor(this.palette().strPanel)
              .border({ width: 1, color: this.palette().strOutline }).enabled(!this.bBusy).onClick(() => this.openBookMatch(oMatch));
          }
        }, (oMatch: BookMatch) => oMatch.nChapter.toString() + '/' + oMatch.nBlock.toString() + '/' + oMatch.nStart.toString());
      }.width('100%').layoutWeight(1);
    }.width('100%').height('100%').backgroundColor(this.palette().strPage);
  }

  @Builder
  private readerNotes()
  {
    Column({ space: 9 })
    {
      Row({ space: 8 })
      {
        Button(this.m_bNoteEditing ? '返回笔记' : '返回正文').height(this.desktop() ? 40 : 48)
          .actionTone(this.palette(), false).enabled(!this.bBusy && !this.m_bNotesBusy).onClick(() => this.back());
        Column({ space: 2 })
        {
          Text('阅读笔记').fontSize(20).fontWeight(FontWeight.Bold).fontColor(this.ink());
          Text(this.oBook?.title ?? '').fontSize(14).fontColor(this.muted()).width('100%').maxLines(1)
            .textOverflow({ overflow: TextOverflow.Ellipsis });
        }.layoutWeight(1).alignItems(HorizontalAlign.Start);
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
      if (this.m_strNotesStatus.length > 0 || this.bBusy)
      {
        Text(this.bBusy ? '正在定位章节…' : this.m_strNotesStatus).fontSize(14).fontColor(this.muted()).width('100%');
      }
      if (this.m_bNoteEditing)
      {
        Text(this.m_oEditingNote?.strChapter ?? this.m_oNoteSpot?.strChapter ?? '').fontColor(this.ink())
          .fontSize(15).fontWeight(FontWeight.Bold).width('100%');
        TextArea({ text: this.m_strNoteDraft, placeholder: '写下此处的阅读笔记' }).maxLength(nNoteTextLimit)
          .fontColor(this.ink()).placeholderColor(this.muted()).backgroundColor(this.palette().strPanel)
          .border({ width: 1, color: this.palette().strControlEdge }).borderRadius(9)
          .enabled(!this.m_bNotesBusy).layoutWeight(1).width('100%')
          .onChange((strText: string) => { this.m_strNoteDraft = strText; });
        Row({ space: 7 })
        {
          Button('保存').actionTone(this.palette(), true).enabled(!this.m_bNotesBusy && this.m_strNoteDraft.trim().length > 0)
            .onClick(() => this.saveNote());
          Button('取消').actionTone(this.palette(), false).enabled(!this.m_bNotesBusy).onClick(() => this.closeNoteEditor());
          Blank();
          if (this.m_oEditingNote)
          {
            Button(this.m_bNoteDeletePending ? '确认删除' : '删除').actionTone(this.palette(), false)
              .enabled(!this.m_bNotesBusy).onClick(() => this.deleteNote());
          }
        }.width('100%');
      }
      else
      {
        Row({ space: 7 })
        {
          Button('写笔记').actionTone(this.palette(), true)
            .enabled(this.m_bNotesReady && !this.m_bNotesBusy && !this.bBusy && this.m_vNotes.length < nNotesPerBook)
            .onClick(() => this.editNote());
          Button('导出本书笔记').actionTone(this.palette(), false)
            .enabled(!this.m_bNotesBusy && !this.bBusy && this.m_vNotes.length > 0).onClick(() => this.exportBookNotes());
        }.width('100%');
        if (this.m_bNotesReady && this.m_vNotes.length === 0 && this.m_strNotesStatus.length === 0)
        {
          Text('本书还没有阅读笔记。').fontSize(14).fontColor(this.muted()).width('100%');
        }
        List({ space: 7 })
        {
          ForEach(this.m_vNotes, (oNote: ReadingNote) =>
          {
            ListItem()
            {
              Column({ space: 7 })
              {
                Text(oNote.strChapter).fontSize(15).fontWeight(FontWeight.Bold).fontColor(this.ink()).width('100%')
                  .maxLines(1).textOverflow({ overflow: TextOverflow.Ellipsis });
                Text(oNote.strText).fontSize(14).fontColor(this.ink()).width('100%')
                  .maxLines(4).textOverflow({ overflow: TextOverflow.Ellipsis });
                Row({ space: 7 })
                {
                  Text(new Date(oNote.nUpdated).toLocaleString()).fontSize(12).fontColor(this.muted()).layoutWeight(1);
                  Button('定位').actionTone(this.palette(), false).enabled(!this.bBusy && !this.m_bNotesBusy)
                    .onClick(() => this.openNote(oNote));
                  Button('编辑').actionTone(this.palette(), false).enabled(!this.bBusy && !this.m_bNotesBusy)
                    .onClick(() => this.editNote(oNote));
                }.width('100%');
              }.width('100%').padding(9).alignItems(HorizontalAlign.Start)
                .backgroundColor(this.palette().strPanel).borderRadius(8)
                .border({ width: 1, color: this.palette().strOutline });
            }
          }, (oNote: ReadingNote) => oNote.strId + '/' + oNote.nUpdated.toString());
        }.width('100%').layoutWeight(1);
      }
    }.width('100%').height('100%').backgroundColor(this.palette().strPage);
  }

  @Builder
  private reader()
  {
    Column({ space: 8 })
    {
      Row({ space: 8 })
      {
        Button('返回').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.back());
        Text(this.oBook?.title ?? '').fontSize(15).fontColor(this.ink()).maxLines(1)
          .layoutWeight(1).textOverflow({ overflow: TextOverflow.Ellipsis });
        Button('目录').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.showReaderContents());
        Button('搜索').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.showBookSearch());
        Button('书签').actionTone(this.palette(), false).onClick(() => this.bookmark());
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
      Scroll(this.oScroll)
      {
        Column({ space: 12 })
        {
          Text(this.vChapters[this.nChapter]?.title ?? '').fontSize(this.nFont + 6)
            .fontColor(this.ink()).fontWeight(FontWeight.Bold).width('100%').padding({ bottom: 9 });
          ForEach(this.vBlocks, (oBlock: ChapterBlock) =>
          {
            if (this.isMatchingBlock(oBlock))
            {
              Text(undefined, { controller: this.m_oMatchText })
              {
                Span(oBlock.strValue.slice(0, this.m_oReaderMatch?.nStart ?? 0));
                Span(this.m_oReaderMatch?.strMatched ?? '').fontColor(this.palette().strSelectedText)
                  .textBackgroundStyle({ color: this.palette().strSelected, radius: 3 });
                Span(oBlock.strValue.slice((this.m_oReaderMatch?.nStart ?? 0) + (this.m_oReaderMatch?.nLength ?? 0)));
              }.id('reader-match').fontSize(this.nFont).fontColor(this.ink()).width('100%')
                .lineHeight(this.nFont * 1.65).textIndent(this.nFont * 2);
            }
            else if (!oBlock.bImage)
            {
              Text(oBlock.strValue).fontSize(this.nFont).fontColor(this.ink()).width('100%')
                .lineHeight(this.nFont * 1.65).textIndent(this.nFont * 2);
            }
            else if (this.bLocal)
            {
              ForEach(this.vBitmaps.filter((oBitmap: Bitmap) => oBitmap.nId === oBlock.nId), (oBitmap: Bitmap) =>
              {
                Image(oBitmap.oImage).width('100%').height(300).objectFit(ImageFit.Contain);
              }, (oBitmap: Bitmap) => oBitmap.nId.toString());
            }
            else
            {
              Image(oBlock.strValue.replace(/^http:\/\//, 'https://'))
                .width('100%').height(300).objectFit(ImageFit.Contain);
            }
          }, (oBlock: ChapterBlock) => this.nChapter.toString() + '/' + oBlock.nId.toString());
        }.padding(16).width('100%').constraintSize({ maxWidth: 940 });
      }.id('reader-scroll').width('100%').layoutWeight(1).backgroundColor(this.palette().strPaper).borderRadius(11)
        .border({ width: 1, color: this.palette().strOutline })
        .onDidScroll(() =>
        {
          if (!this.bRestoring && this.m_eReaderTool === ReaderTool.None)
          {
            clearTimeout(this.nSaveTimer);
            this.nSaveTimer = setTimeout(() => this.saveSpot(), 330);
          }
        });
      Row({ space: 8 })
      {
        Button('上一章').actionTone(this.palette(), false).enabled(this.nChapter > 0 && !this.bBusy)
          .onClick(() => this.openChapter(this.nChapter - 1));
        Text((this.nChapter + 1).toString() + ' / ' + this.vChapters.length.toString())
          .textAlign(TextAlign.Center).fontColor(this.muted()).layoutWeight(1);
        Button('笔记').actionTone(this.palette(), false).enabled(!this.bBusy).onClick(() => this.showNotes());
        Button('下一章').actionTone(this.palette(), false)
          .enabled(this.nChapter + 1 < this.vChapters.length && !this.bBusy)
          .onClick(() => this.openChapter(this.nChapter + 1));
      }.width('100%').padding(7).backgroundColor(this.palette().strChrome).borderRadius(10);
    }.width('100%').height('100%')
      .visibility(this.m_eReaderTool === ReaderTool.None ? Visibility.Visible : Visibility.Hidden);
  }

  @Builder
  private account()
  {
    Scroll()
    {
      Column({ space: 12 })
      {
        Text('我的').fontSize(24).fontWeight(FontWeight.Bold).fontColor(this.ink());
        Row({ space: 8 })
        {
          Text(this.strAccount.length > 0 ? this.strAccount : '尚未登录').fontSize(16)
            .fontWeight(FontWeight.Medium).fontColor(this.ink()).layoutWeight(1);
          if (this.strAccount.length > 0)
          {
            Button('退出登录').actionTone(this.palette(), false).enabled(!this.bDownloading && !this.bBusy)
              .onClick(() => this.logout());
          }
          else
          {
            Button('登录文库').actionTone(this.palette(), true).enabled(!this.bDownloading && !this.bBusy)
              .onClick(() => this.showLogin());
          }
        }.width('100%').padding(11).borderRadius(11).backgroundColor(this.palette().strChrome)
          .border({ width: 1, color: this.palette().strOutline });
        Column({ space: 8 })
        {
          Text('阅读外观').fontWeight(FontWeight.Bold).fontColor(this.ink());
          Row({ space: 7 })
          {
            ForEach(vThemes, (strTheme: string, nChoice: number) =>
            {
              Button(strTheme).choiceTone(this.palette(), this.nTheme === nChoice, false).onClick(() =>
              {
                this.nTheme = nChoice;
                this.store('theme', nChoice);
              });
            }, (strTheme: string) => strTheme);
          };
          Row({ space: 8 })
          {
            Button('字号 −').actionTone(this.palette(), false).onClick(() =>
            {
              this.nFont = Math.max(13, this.nFont - 1);
              this.store('font', this.nFont);
            });
            Text(this.nFont.toString()).fontColor(this.ink());
            Button('字号 +').actionTone(this.palette(), false).onClick(() =>
            {
              this.nFont = Math.min(36, this.nFont + 1);
              this.store('font', this.nFont);
            });
          };
        }.width('100%').alignItems(HorizontalAlign.Start).padding(11).borderRadius(11)
          .backgroundColor(this.palette().strPanel).border({ width: 1, color: this.palette().strOutline });
        Text('阅读历史').fontWeight(FontWeight.Bold).fontColor(this.ink()).width('100%')
          .padding(8).borderRadius(8).backgroundColor(this.palette().strSection);
        ForEach(this.vHistory, (oSpot: ReadingSpot) =>
        {
          Text(oSpot.strTitle + ' · ' + oSpot.strChapter).fontColor(this.ink()).maxLines(2).width('100%')
            .padding(9).backgroundColor(this.palette().strPanel).borderRadius(8)
            .border({ width: 1, color: this.palette().strOutline }).hoverEffect(HoverEffect.Highlight)
            .onClick(() => this.openBook(oSpot.nId, oSpot));
        }, (oSpot: ReadingSpot) => oSpot.nId.toString());
        Text('书签').fontWeight(FontWeight.Bold).fontColor(this.ink()).width('100%')
          .padding(8).borderRadius(8).backgroundColor(this.palette().strSection);
        ForEach(this.vMarks, (oSpot: ReadingSpot, nIndex: number) =>
        {
          Row({ space: 7 })
          {
            Text(oSpot.strTitle + ' · ' + oSpot.strChapter).fontColor(this.ink()).maxLines(2).layoutWeight(1)
              .onClick(() => this.openBook(oSpot.nId, oSpot));
            Button('删除').actionTone(this.palette(), false).onClick(() =>
            {
              this.vMarks = this.vMarks.filter((_oEntry: ReadingSpot, nOther: number) => nOther !== nIndex);
              this.store('bookmarks', JSON.stringify(this.vMarks));
            });
          }.width('100%').padding(8).backgroundColor(this.palette().strPanel).borderRadius(8)
            .border({ width: 1, color: this.palette().strOutline });
        }, (_oSpot: ReadingSpot, nIndex: number) => nIndex.toString());
        Text('轻小说文库 ' + (this.strAppVersion || '版本未知') + ' · SDK ' + wenku8.sdkVersion())
          .fontSize(13).fontColor(this.muted());
        Row({ space: 8 })
        {
          Button('检查更新').actionTone(this.palette(), false).enabled(!this.bCheckingUpdate)
            .onClick(() => this.checkForUpdates());
          if (this.strReleaseUrl.length > 0)
          {
            Button('打开发布页').actionTone(this.palette(), true).onClick(() => this.openUpdateRelease());
          }
        };
        if (this.strUpdateStatus.length > 0)
        {
          Text(this.strUpdateStatus).fontSize(13).fontColor(this.muted());
        }
        Text(strRepositoryUrl).fontSize(13).fontColor(this.accent())
          .copyOption(CopyOptions.LocalDevice);
      }.alignItems(HorizontalAlign.Start).padding(6).width('100%');
    }.width('100%').height('100%');
  }

  @Builder
  private content()
  {
    Column({ space: 5 })
    {
      Column()
      {
        if (this.strPage === 'reader')
        {
          Stack()
          {
            // Keep the reader's Scroller mounted so closing the directory does not
            // request the chapter again or recreate its scroll position.
            this.reader();
            if (this.m_eReaderTool === ReaderTool.Contents)
            {
              this.readerContents();
            }
            else if (this.m_eReaderTool === ReaderTool.Search)
            {
              this.readerSearch();
            }
            else if (this.m_eReaderTool === ReaderTool.Notes)
            {
              this.readerNotes();
            }
          }.width('100%').height('100%');
        }
        else if (this.m_eReaderTool === ReaderTool.Search)
        {
          this.readerSearch();
        }
        else if (this.strPage === 'details')
        {
          this.details();
        }
        else if (this.nSection === 3)
        {
          this.account();
        }
        else
        {
          this.library();
        }
      }.layoutWeight(1).width('100%');
      if (this.strStatus.length > 0 || this.strDownload.length > 0)
      {
        Text(this.strStatus.length > 0 ? this.strStatus : this.strDownload)
          .fontSize(13).fontColor(this.ink()).width('100%').padding(7)
          .backgroundColor(this.palette().strSection).borderRadius(8)
          .visibility(this.m_eReaderTool === ReaderTool.None ? Visibility.Visible : Visibility.Hidden);
      }
    }.height('100%').width('100%').padding(this.desktop() ? 19 : 9);
  }

  build()
  {
    Stack()
    {
      if (this.desktop())
      {
        Row()
        {
          this.nav(true);
          Column() { this.content(); }.height('100%').layoutWeight(1);
        }.width('100%').height('100%');
      }
      else
      {
        Column()
        {
          Column() { this.content(); }.width('100%').layoutWeight(1);
          if (this.strPage === 'library')
          {
            this.nav(false);
          }
        }.width('100%').height('100%');
      }
      Column()
      {
        if (this.bLogin)
        {
          Row({ space: 10 })
          {
            Button('返回').actionTone(this.palette(), false).onClick(() => this.closeLogin());
            Text('登录文库').fontSize(18).fontWeight(FontWeight.Medium).fontColor(this.ink()).layoutWeight(1);
          }.width('100%').padding(10).backgroundColor(this.palette().strChrome)
            .border({ width: { bottom: 1 }, color: this.palette().strOutline });
        }
        Web({ src: strLoginUrl, controller: this.oWeb }).width('100%').layoutWeight(1)
          .javaScriptAccess(true).domStorageAccess(true).fileAccess(false).mixedMode(MixedMode.None)
          .javaScriptProxy({ object: this.oBrowser, name: 'Wenku8Transport',
            methodList: ['complete', 'failed'], controller: this.oWeb })
          .onLoadIntercept((oEvent: OnLoadInterceptEvent) =>
            oEvent.data.isMainFrame() && !isLibraryUrl(oEvent.data.getRequestUrl()))
          .onPageBegin(() =>
          {
            this.bReady = false;
            this.oBrowser.invalidate();
          })
          .onPageEnd((oEvent: OnPageEndEvent) =>
          {
            this.bReady = isLibraryUrl(oEvent.url);
            this.probe();
          })
          .onErrorReceive((oEvent: OnErrorReceiveEvent) =>
          {
            if (this.bLogin && oEvent.request.isMainFrame())
            {
              this.strStatus = '登录页无法加载，请检查网络或应用联网权限。';
            }
          });
        if (this.bLogin && this.strStatus.length > 0)
        {
          Text(this.strStatus).fontSize(13).fontColor(this.muted()).padding(8);
        }
      }.width(this.bLogin ? '100%' : 1).height(this.bLogin ? '100%' : 1)
        .opacity(this.bLogin ? 1 : 0).backgroundColor(this.palette().strPanel)
        .hitTestBehavior(this.bLogin ? HitTestMode.Default : HitTestMode.None);
    }.width('100%').height('100%').backgroundColor(this.palette().strPage)
      .onSizeChange((_oOld: SizeOptions, oNew: SizeOptions) =>
      {
        this.nWidth = Number(oNew.width);
      });
  }
}

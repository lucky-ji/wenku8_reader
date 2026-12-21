// SPDX-License-Identifier: LicenseRef-MITNC-1.0

export interface ChapterBlock
{
  nId: number;
  strValue: string;
  bImage: boolean;
}

export interface BookMatch
{
  nChapter: number;
  nBlock: number;
  nStart: number;
  nLength: number;
  strChapter: string;
  strMatched: string;
  strSnippet: string;
}

export const nBookSearchLimit: number = 150;

export function splitChapter(strText: string): ChapterBlock[]
{
  const vSegments = strText.split('<!--image-->');
  const vResult: ChapterBlock[] = [];
  vSegments.forEach((strSegment: string, nIndex: number) =>
  {
    const strValue = strSegment.trim();
    if (nIndex % 2 === 1 && nIndex + 1 < vSegments.length)
    {
      if (/^https?:\/\/(img\.wenku8\.com|pic\.wenku8\.com|pic\.777743\.xyz)\//.test(strValue))
      {
        vResult.push({ nId: vResult.length, strValue: strValue, bImage: true });
      }
    }
    else
    {
      strValue.split(/\r?\n/).forEach((strLine: string) =>
      {
        if (strLine.trim().length > 0)
        {
          vResult.push({ nId: vResult.length, strValue: strLine.trim(), bImage: false });
        }
      });
    }
  });
  return vResult;
}

export function literalPattern(strQuery: string): RegExp
{
  return new RegExp(strQuery.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'), 'giu');
}

export function findChapterMatches(vBlocks: ChapterBlock[], nChapter: number, strChapter: string,
  oPattern: RegExp, nLimit: number): BookMatch[]
{
  const vMatches: BookMatch[] = [];
  for (const oBlock of vBlocks)
  {
    if (oBlock.bImage)
    {
      continue;
    }
    oPattern.lastIndex = 0;
    let oMatch: RegExpExecArray | null = oPattern.exec(oBlock.strValue);
    while (oMatch && oMatch[0].length > 0 && vMatches.length < nLimit)
    {
      const nStart = oMatch.index;
      const nAfter = nStart + oMatch[0].length;
      const nFrom = Math.max(0, nStart - 24);
      const nTo = Math.min(oBlock.strValue.length, nAfter + 36);
      vMatches.push({ nChapter: nChapter, nBlock: oBlock.nId, nStart: nStart,
        nLength: oMatch[0].length, strChapter: strChapter, strMatched: oMatch[0],
        strSnippet: (nFrom > 0 ? '…' : '') + oBlock.strValue.slice(nFrom, nTo) +
          (nTo < oBlock.strValue.length ? '…' : '') });
      oMatch = oPattern.exec(oBlock.strValue);
    }
    if (vMatches.length >= nLimit)
    {
      break;
    }
  }
  return vMatches;
}

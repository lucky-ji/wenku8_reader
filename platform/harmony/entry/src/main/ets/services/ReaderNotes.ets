// SPDX-License-Identifier: LicenseRef-MITNC-1.0
import { common } from '@kit.AbilityKit';
import { util } from '@kit.ArkTS';
import { BusinessError } from '@kit.BasicServicesKit';
import { fileIo, picker } from '@kit.CoreFileKit';

export interface ReadingNote
{
  strId: string;
  nChapter: number;
  nOffset: number;
  strChapter: string;
  strText: string;
  nUpdated: number;
}

export const nNoteTextLimit: number = 2000;
export const nNotesPerBook: number = 1000;

function notePath(strDirectory: string, nBook: number): string
{
  if (strDirectory.length === 0 || !Number.isInteger(nBook) || nBook <= 0)
  {
    throw new Error('Invalid notebook path');
  }
  return `${strDirectory}/reader-notes-${nBook}.json`;
}

export async function readNotes(strDirectory: string, nBook: number): Promise<ReadingNote[]>
{
  const strPath = notePath(strDirectory, nBook);
  let strData: string;
  try
  {
    if ((await fileIo.stat(strPath)).size > 16 * 1024 * 1024)
    {
      throw new Error('Notebook exceeds size limit');
    }
    strData = await fileIo.readText(strPath);
  }
  catch (oError)
  {
    if ((oError as BusinessError).code === 13900002)
    {
      return [];
    }
    throw new Error('Notebook could not be read');
  }
  const vNotes = JSON.parse(strData) as ReadingNote[];
  if (!Array.isArray(vNotes) || vNotes.length > nNotesPerBook || vNotes.some((oNote: ReadingNote) =>
    !oNote || typeof oNote.strId !== 'string' || !Number.isInteger(oNote.nChapter) ||
      oNote.nChapter <= 0 || !Number.isFinite(oNote.nOffset) || oNote.nOffset < 0 ||
      typeof oNote.strChapter !== 'string' || typeof oNote.strText !== 'string' ||
      oNote.strText.length > nNoteTextLimit || !Number.isFinite(oNote.nUpdated)))
  {
    throw new Error('Notebook data is invalid');
  }
  return vNotes;
}

async function writeText(strPath: string, strText: string): Promise<void>
{
  const oBytes = new util.TextEncoder().encodeInto(strText);
  try
  {
    const oFile = await fileIo.open(strPath, fileIo.OpenMode.WRITE_ONLY | fileIo.OpenMode.CREATE | fileIo.OpenMode.TRUNC);
    try
    {
      let nWritten = 0;
      while (nWritten < oBytes.length)
      {
        const nBytes = await fileIo.write(oFile.fd, oBytes.slice(nWritten).buffer as ArrayBuffer);
        if (nBytes <= 0)
        {
          throw new Error('Incomplete note write');
        }
        nWritten += nBytes;
      }
      await fileIo.fsync(oFile.fd);
    }
    finally
    {
      await fileIo.close(oFile);
    }
  }
  catch
  {
    throw new Error('Notebook could not be written');
  }
}

export async function writeNotes(strDirectory: string, nBook: number, vNotes: ReadingNote[]): Promise<void>
{
  const strPath = notePath(strDirectory, nBook);
  const strTemporary = `${strPath}.${util.generateRandomUUID()}.tmp`;
  try
  {
    await writeText(strTemporary, JSON.stringify(vNotes));
    await fileIo.rename(strTemporary, strPath);
  }
  catch
  {
    await fileIo.unlink(strTemporary).catch(() => {});
    throw new Error('Notebook could not be saved');
  }
}

export async function exportNotes(oContext: common.UIAbilityContext, nBook: number, strTitle: string,
  vNotes: ReadingNote[]): Promise<boolean>
{
  const oOptions = new picker.DocumentSaveOptions();
  oOptions.newFileNames = [`轻小说文库-笔记-${nBook}.txt`];
  const vPaths = await new picker.DocumentViewPicker(oContext).save(oOptions);
  if (vPaths.length === 0)
  {
    return false;
  }
  const vLines = vNotes.map((oNote: ReadingNote) =>
    oNote.strChapter + '\n' + new Date(oNote.nUpdated).toLocaleString() + '\n' + oNote.strText);
  await writeText(vPaths[0], strTitle + '\n\n' + vLines.join('\n\n') + '\n');
  return true;
}

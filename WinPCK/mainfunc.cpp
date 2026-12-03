//////////////////////////////////////////////////////////////////////
// mainfunc.cpp: WinPCK interface thread part
// Open and display pck files, find files, and record browsing locations
//
// This program is written by Li Qiufeng/stsm/liqf
//
// This code is expected to be open source. Please retain the original author information for any modified release based on this code.
//
// 2012.4.10
// 2012.10.10.OK
//////////////////////////////////////////////////////////////////////

#pragma warning ( disable : 4995 )
#pragma warning ( disable : 4311 )
#pragma warning ( disable : 4005 )

#include "tlib.h"
#include "resource.h"
#include "winmain.h"
#include <shlwapi.h>
#include "OpenSaveDlg.h"
#include <stdio.h>
#include "StopWatch.h"

BOOL TInstDlg::OpenPckFile(const wchar_t *lpszFileToOpen, BOOL isReOpen)
{

	CStopWatch	timer;
	wchar_t	szString[64];
	int		iListTopView;

	m_currentNodeOnShow = NULL;

	if(0 != *lpszFileToOpen && lpszFileToOpen != m_Filename) {
		wcscpy_s(m_Filename, MAX_PATH, lpszFileToOpen);
	}

	if(!isReOpen) {

		*m_FolderBrowsed = 0;
	} else {
		//record location
		iListTopView = ListView_GetTopIndex(GetDlgItem(IDC_LIST));
	}

	if(0 != *lpszFileToOpen || OpenSingleFile(hWnd, m_Filename, TEXT_FILE_FILTER)) {
		timer.start();

		//Convert file name format 
		if(WINPCK_OK == pck_open(m_Filename)) {
			::EnableWindow(GetDlgItem(IDC_EDIT_PCK_PATH), TRUE);
			timer.stop();
			swprintf_s(szString, 64, GetLoadStrW(IDS_STRING_OPENOK), timer.getElapsedTime());
			//SetStatusBarText(4, szString);
			SetStatusBarInfo(szString);

			//SetStatusBarText(0, _tcsrchr(m_Filename, TEXT('\\')) + 1);
			SetStatusBarTitle(wcsrchr(m_Filename, L'\\') + 1);
			//SetStatusBarText(3, TEXT(""));
			ClearStatusBarProgress();

			//_stprintf_s(szString, 64, GetLoadStr(IDS_STRING_OPENFILESIZE), pck_filesize());
			//SetStatusBarText(1, szString);
			SetStatusBarFileSize(pck_filesize());

			//_stprintf_s(szString, 64, GetLoadStr(IDS_STRING_OPENFILECOUNT), pck_filecount());
			//SetStatusBarText(2, szString);
			SetStatusBarFileCount(pck_filecount());

			if(isReOpen) {
				ShowPckFiles(pck_getFileEntryByPath(m_FolderBrowsed));
				ListView_EnsureVisible(GetDlgItem(IDC_LIST), iListTopView, NULL);
				ListView_EnsureVisible(GetDlgItem(IDC_LIST), iListTopView + ListView_GetCountPerPage(GetDlgItem(IDC_LIST)) - 1, NULL);
			} else
				ShowPckFiles(pck_getRootNode());

			return TRUE;
		} else {
			::EnableWindow(GetDlgItem(IDC_EDIT_PCK_PATH), FALSE);
			SetDlgItemTextW(IDC_EDIT_PCK_PATH, L"");
			//SetStatusBarText(4, GetLoadStr(IDS_STRING_PROCESS_ERROR));
			SetStatusBarInfo(GetLoadStrW(IDS_STRING_PROCESS_ERROR));
			pck_close();
			return FALSE;
		}

	}
	//SetStatusBarText(4, GetLoadStr(IDS_STRING_OPENFAIL));
	SetStatusBarInfo(GetLoadStrW(IDS_STRING_OPENFAIL));
	return FALSE;

}

void ShowFilelistCallback(void* _in_param, int sn, const wchar_t *lpszFilename, int entry_type, unsigned __int64 qwFileSize, unsigned __int64 qwFileSizeCompressed, void* fileEntry)
{
	TInstDlg * const pThis = (TInstDlg*)_in_param;

	const HWND	hList = pThis->GetDlgItem(IDC_LIST);

	if (PCK_ENTRY_TYPE_DOTDOT != (PCK_ENTRY_TYPE_DOTDOT & entry_type)) {
		wchar_t	szClearTextSize[CHAR_NUM_LEN], szCipherTextSize[CHAR_NUM_LEN];
		wchar_t	szCompressionRatio[CHAR_NUM_LEN];

		if (0 == qwFileSize)
			wcscpy(szCompressionRatio, L"-");
		else
			swprintf_s(szCompressionRatio, CHAR_NUM_LEN, L"%.1f%%", qwFileSizeCompressed / (float)qwFileSize * 100.0);

		pThis->InsertList(hList, sn,
			LVIF_PARAM | LVIF_IMAGE, (PCK_ENTRY_TYPE_FOLDER == (PCK_ENTRY_TYPE_FOLDER & entry_type)) ? IMGLIST_FOLDER : IMGLIST_FILE,
			fileEntry, 4,
			lpszFilename,
			StrFormatByteSizeW(qwFileSize, szClearTextSize, CHAR_NUM_LEN),
			StrFormatByteSizeW(qwFileSizeCompressed, szCipherTextSize, CHAR_NUM_LEN),
			szCompressionRatio);

	}
	else {
		//PCK_ENTRY_TYPE_DOTDOT can only be a folder
		pThis->InsertList(hList, sn,
			LVIF_PARAM | LVIF_IMAGE, IMGLIST_FOLDER,
			fileEntry, 1,
			lpszFilename
		);
	}
#ifdef _DEBUG
	wchar_t szPrintLine[1024];
	swprintf(szPrintLine, L"%s\t%s\t%llu\t%llu\r\n", lpszFilename, (PCK_ENTRY_TYPE_FOLDER == (PCK_ENTRY_TYPE_FOLDER & entry_type)) ? L"Folder" : L"File", qwFileSize, qwFileSizeCompressed);
	OutputDebugStringW(szPrintLine);
#endif

}

VOID TInstDlg::SearchPckFiles()
{
	if(0 == pck_filecount())return;

	HWND	hList = GetDlgItem(IDC_LIST);

	//Show search text
	wchar_t	szPrintf[64];
	swprintf_s(szPrintf, 64, GetLoadStrW(IDS_STRING_SEARCHING), m_szStrToSearch);
	SendDlgItemMessageW(IDC_STATUS, SB_SETTEXTW, 4, (LPARAM)szPrintf);

	ListView_DeleteAllItems(hList);

	//Clear browsing history
	*m_FolderBrowsed = 0;
	SetDlgItemTextW(IDC_EDIT_PCK_PATH, L"\\");

	::SendMessage(hList, WM_SETREDRAW, FALSE, 0);

	DWORD dwFoundCount = pck_searchByName(m_szStrToSearch, this, ShowFilelistCallback);

	::SendMessage(hList, WM_SETREDRAW, TRUE, 0);

	swprintf_s(szPrintf, 64, GetLoadStrW(IDS_STRING_SEARCHOK), m_szStrToSearch, dwFoundCount);
	SendDlgItemMessageW(IDC_STATUS, SB_SETTEXTW, 4, (LPARAM)szPrintf);

}

VOID TInstDlg::ShowPckFiles(const PCK_UNIFIED_FILE_ENTRY*	lpNodeToShow)
{
	HWND	hList = GetDlgItem(IDC_LIST);

	if (NULL == lpNodeToShow) {
		MessageBoxW(L"Node Not Found!!!\r\nShow Root Node");
		lpNodeToShow = pck_getRootNode();
	}

	m_currentNodeOnShow = lpNodeToShow;
	pck_getNodeRelativePath(m_FolderBrowsed, lpNodeToShow);
	UpdatePathEdit();

	ListView_DeleteAllItems(hList);

	::SendMessage(hList, WM_SETREDRAW, FALSE, 0);

	pck_listByNode(lpNodeToShow, this, ShowFilelistCallback);

	::SendMessage(hList, WM_SETREDRAW, TRUE, 0);

}

void TInstDlg::UpdatePathEdit()
{
	if (*m_FolderBrowsed) {
		std::wstring currentPath = L"\\";
		currentPath += m_FolderBrowsed;
		SetDlgItemTextW(IDC_EDIT_PCK_PATH,
			currentPath.size() < MAX_PATH ? currentPath.c_str() : m_FolderBrowsed);
	} else {
		SetDlgItemTextW(IDC_EDIT_PCK_PATH, L"\\");
	}
}

void TInstDlg::NavigateToPath()
{
	if (!pck_IsValidPck() || pck_isThreadWorking())
		return;

	wchar_t input[MAX_PATH] = {};
	GetDlgItemTextW(IDC_EDIT_PCK_PATH, input, MAX_PATH);

	std::wstring enteredPath(input);
	for (wchar_t& ch : enteredPath) {
		if (L'/' == ch)
			ch = L'\\';
	}

	std::vector<std::wstring> pathParts;
	auto appendPathParts = [&pathParts](const std::wstring& path) {
		size_t start = 0;
		while (start < path.size()) {
			while (start < path.size() && L'\\' == path[start])
				++start;
			size_t end = path.find(L'\\', start);
			if (std::wstring::npos == end)
				end = path.size();

			if (end > start) {
				std::wstring part = path.substr(start, end - start);
				if (L".." == part) {
					if (!pathParts.empty())
						pathParts.pop_back();
				} else if (L"." != part) {
					pathParts.push_back(part);
				}
			}
			start = end + 1;
		}
	};

	bool pathTooLong = false;
	auto findFolder = [&](bool includeCurrentPath) -> const PCK_UNIFIED_FILE_ENTRY* {
		pathParts.clear();
		if (includeCurrentPath)
			appendPathParts(m_FolderBrowsed);
		appendPathParts(enteredPath);

		std::wstring normalizedPath;
		for (const std::wstring& part : pathParts) {
			if (!normalizedPath.empty())
				normalizedPath += L'\\';
			normalizedPath += part;
		}
		if (!normalizedPath.empty())
			normalizedPath += L'\\';

		if (normalizedPath.size() >= MAX_PATH) {
			pathTooLong = true;
			return nullptr;
		}

		wchar_t path[MAX_PATH] = {};
		wcscpy_s(path, normalizedPath.c_str());
		const PCK_UNIFIED_FILE_ENTRY* entry = pck_getFileEntryByPath(path);
		return entry && (PCK_ENTRY_TYPE_FOLDER & entry->entryType) ? entry : nullptr;
	};

	const bool isRooted = !enteredPath.empty() && L'\\' == enteredPath.front();
	const size_t firstSeparator = enteredPath.find(L'\\');
	const std::wstring firstPart = enteredPath.substr(0, firstSeparator);
	const bool isRelativeTraversal = L"." == firstPart || L".." == firstPart;
	const bool hasMultipleParts = std::wstring::npos != firstSeparator;

	const PCK_UNIFIED_FILE_ENTRY* entry = nullptr;
	if (isRooted || (hasMultipleParts && !isRelativeTraversal)) {
		entry = findFolder(false);
		if (nullptr == entry && !isRooted)
			entry = findFolder(true);
	} else {
		entry = findFolder(true);
	}

	if (nullptr == entry) {
		UpdatePathEdit();
		SetStatusBarInfo(pathTooLong ? L"Path is too long" : L"Folder not found");
		return;
	}

	ShowPckFiles(entry);
}

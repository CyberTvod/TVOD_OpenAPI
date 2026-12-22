#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <shlwapi.h>
#include "source_api.h"

#define LIST_NAME L"本地片单"
#define LIST_VERSION L"1.0"
#define LIST_FILE L"playlist.txt"
#define LIST_LINK L"playlist://"
#define MAX_LISTNUM 1000//片单条目上限
#define MAX_LISTSIZE (4 * 1024 * 1024)//片单文件大小上限，字节

//************************************************************************************************//
//TVOD 来源插件示例：本地片单
//读取数据目录下的 playlist.txt（UTF-8），每行一个分集，字段以制表符分隔：影片名、分集名、播放地址
//影片名相同的行归为同一部影片。示例覆盖搜索、解析、分集和播放，不访问网络
//************************************************************************************************//
typedef struct _EO_LISTITEM
{
	wchar_t szTitle[SOURCE_TITLELEN];
	wchar_t szPart[SOURCE_TITLELEN];
	wchar_t szUrl[SOURCE_URLLEN];
}LISTITEM, *PLISTITEM;

static wchar_t g_szFile[MAX_PATH + 32];//仅在 pInit 中写入，此后只读，多线程访问无需加锁

static int SetError(wchar_t *szError, const wchar_t *szText)
{
	wcsncpy_s(szError, SOURCE_ERRORLEN, szText, _TRUNCATE);
	return 0;
}

//************************************************************************************************//
//片单读取
//每次请求重新读取文件，不保留共享状态，因此各接口可并发调用
//************************************************************************************************//
//读取文件并转换为 UTF-16，失败返回 NULL，由调用方 free
static wchar_t *LoadText(void)
{
	HANDLE hFile = CreateFileW(g_szFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	DWORD dwSize = hFile != INVALID_HANDLE_VALUE ? GetFileSize(hFile, NULL) : 0;
	DWORD dwRead = 0;
	char *szUtf8 = NULL;
	wchar_t *szText = NULL;
	if (hFile == INVALID_HANDLE_VALUE)
		return NULL;

	if (dwSize <= MAX_LISTSIZE)
	{
		szUtf8 = (char *)calloc((size_t)dwSize + 1, 1);
		szText = (wchar_t *)calloc((size_t)dwSize + 1, sizeof(wchar_t));
	}
	if (szUtf8 == NULL || szText == NULL || !ReadFile(hFile, szUtf8, dwSize, &dwRead, NULL)
		|| MultiByteToWideChar(CP_UTF8, 0, szUtf8, -1, szText, (int)dwSize + 1) == 0)
	{
		free(szText);
		szText = NULL;
	}
	free(szUtf8);
	CloseHandle(hFile);
	return szText;
}

//解析一行，字段缺失或超长时返回 0
static int SetItem(PLISTITEM pItem, wchar_t *szLine)
{
	wchar_t *pPart = wcschr(szLine, L'\t');
	wchar_t *pUrl = pPart ? wcschr(pPart + 1, L'\t') : NULL;
	if (pUrl == NULL || pPart == szLine || pUrl[1] == 0 || wcslen(pUrl + 1) >= SOURCE_URLLEN)
		return 0;

	*pPart = 0;
	*pUrl = 0;
	wcsncpy_s(pItem->szTitle, SOURCE_TITLELEN, szLine, _TRUNCATE);
	wcsncpy_s(pItem->szPart, SOURCE_TITLELEN, pPart + 1, _TRUNCATE);
	wcscpy_s(pItem->szUrl, SOURCE_URLLEN, pUrl + 1);
	return 1;
}

//读取全部条目，*pNum 为条目数。失败返回 NULL 并写入原因，由调用方 free
static PLISTITEM LoadList(int *pNum, wchar_t *szError)
{
	wchar_t *szText = LoadText();
	wchar_t *pNext = NULL;
	PLISTITEM pList = (PLISTITEM)calloc(MAX_LISTNUM, sizeof(LISTITEM));
	*pNum = 0;
	if (szText == NULL || pList == NULL)
	{
		SetError(szError, szText ? L"内存不足" : L"无法读取片单文件 playlist.txt");
		free(szText);
		free(pList);
		return NULL;
	}

	//跳过 UTF-8 BOM
	for (wchar_t *pLine = wcstok_s(szText[0] == 0xFEFF ? szText + 1 : szText, L"\r\n", &pNext); pLine && *pNum < MAX_LISTNUM; pLine = wcstok_s(NULL, L"\r\n", &pNext))
		*pNum += SetItem(&pList[*pNum], pLine);
	free(szText);
	return pList;
}

//分集标识取播放地址的 64 位 FNV-1a 哈希：相同地址恒定得到相同标识，与条目在文件中的位置无关
static void SetPartID(const LISTITEM *pItem, wchar_t *szID)
{
	unsigned long long uHash = 14695981039346656037ULL;
	for (const wchar_t *pText = pItem->szUrl; *pText; pText++)
		uHash = (uHash ^ *pText) * 1099511628211ULL;
	swprintf(szID, SOURCE_IDLEN, L"%016llx", uHash);
}

//条目 nIndex 所属影片的分集数；该影片已在前面的条目中出现时返回 0
static int CheckPartNum(const LISTITEM *pList, int nNum, int nIndex)
{
	int nCount = 0;
	for (int i = 0; i < nNum; i++)
	{
		if (wcscmp(pList[i].szTitle, pList[nIndex].szTitle) != 0)
			continue;
		if (i < nIndex)
			return 0;
		nCount++;
	}
	return nCount;
}

//************************************************************************************************//
//接口实现
//************************************************************************************************//
static void InitList(const wchar_t *szDataDir)
{
	if (swprintf(g_szFile, sizeof(g_szFile) / sizeof(g_szFile[0]), L"%ls\\" LIST_FILE, szDataDir) < 0)
		g_szFile[0] = 0;
}

static int MatchText(const wchar_t *szText)
{
	return _wcsnicmp(szText, LIST_LINK, wcslen(LIST_LINK)) == 0;
}

static int SearchItem(const wchar_t *szKey, int nPage, PSOURCEITEM *ppItem, int *pNum, int *pMore, SOURCEPUSH pPush, void *pUser, wchar_t *szError)
{
	int nList = 0;
	PLISTITEM pList = NULL;
	(void)pPush;
	(void)pUser;
	*ppItem = NULL;
	*pNum = 0;
	*pMore = 0;
	if (nPage > 1)
		return 1;//全部结果已在第一页返回

	pList = LoadList(&nList, szError);
	if (pList == NULL)
		return 0;

	*ppItem = (PSOURCEITEM)calloc((size_t)nList + 1, sizeof(SOURCEITEM));
	for (int i = 0; i < nList && *ppItem; i++)
	{
		PSOURCEITEM pItem = &(*ppItem)[*pNum];
		int nPart = StrStrIW(pList[i].szTitle, szKey) ? CheckPartNum(pList, nList, i) : 0;
		if (nPart == 0)
			continue;

		wcscpy_s(pItem->szTitle, SOURCE_TITLELEN, pList[i].szTitle);
		if (nPart > 1)
			swprintf(pItem->szMeta, SOURCE_NAMELEN, L"共 %d 集", nPart);
		swprintf(pItem->szLink, SOURCE_URLLEN, LIST_LINK L"%ls", pList[i].szTitle);
		pItem->bSeries = nPart > 1;
		(*pNum)++;
	}
	free(pList);
	return *ppItem ? 1 : SetError(szError, L"内存不足");
}

static void FreeInfo(PSOURCEINFO pInfo)
{
	if (pInfo)
		free(pInfo->pPart);
	free(pInfo);
}

static int ParseText(const wchar_t *szText, PSOURCEINFO *ppInfo, wchar_t *szError)
{
	const wchar_t *szTitle = szText + wcslen(LIST_LINK);
	int nList = 0;
	PLISTITEM pList = NULL;
	PSOURCEINFO pInfo = NULL;
	*ppInfo = NULL;
	if (!MatchText(szText))
		return SetError(szError, L"不支持的链接格式");
	pList = LoadList(&nList, szError);
	if (pList == NULL)
		return 0;

	pInfo = (PSOURCEINFO)calloc(1, sizeof(SOURCEINFO));
	if (pInfo)
		pInfo->pPart = (PSOURCEPART)calloc((size_t)nList + 1, sizeof(SOURCEPART));
	for (int i = 0; i < nList && pInfo && pInfo->pPart; i++)
	{
		if (wcscmp(pList[i].szTitle, szTitle) != 0)
			continue;
		wcscpy_s(pInfo->pPart[pInfo->nPartNum].szTitle, SOURCE_TITLELEN, pList[i].szPart);
		SetPartID(&pList[i], pInfo->pPart[pInfo->nPartNum++].szID);
	}
	free(pList);
	if (pInfo == NULL || pInfo->nPartNum == 0)
	{
		SetError(szError, pInfo && pInfo->pPart ? L"片单中不存在该影片" : L"内存不足");
		FreeInfo(pInfo);
		return 0;
	}
	wcsncpy_s(pInfo->szTitle, SOURCE_TITLELEN, szTitle, _TRUNCATE);
	*ppInfo = pInfo;
	return 1;
}

static int PlayPart(const wchar_t *szID, int nQuality, int nTry, PSOURCEPLAY pPlay, wchar_t *szError)
{
	wchar_t szCurrent[SOURCE_IDLEN];
	int nList = 0;
	PLISTITEM pList = NULL;
	(void)nQuality;//仅提供一档清晰度
	(void)nTry;//仅有一个播放地址
	memset(pPlay, 0, sizeof(SOURCEPLAY));
	pList = LoadList(&nList, szError);
	if (pList == NULL)
		return 0;

	for (int i = 0; i < nList && pPlay->szVideo[0] == 0; i++)
	{
		SetPartID(&pList[i], szCurrent);
		if (wcscmp(szCurrent, szID) == 0)
			wcscpy_s(pPlay->szVideo, SOURCE_URLLEN, pList[i].szUrl);
	}
	free(pList);
	if (pPlay->szVideo[0] == 0)
		return SetError(szError, L"该分集已从片单中移除");

	pPlay->nQuality = 1;
	pPlay->nFormatNum = 1;
	pPlay->aFormat[0].nQuality = 1;
	pPlay->aFormat[0].bOpen = 1;
	wcscpy_s(pPlay->aFormat[0].szName, sizeof(pPlay->aFormat[0].szName) / sizeof(pPlay->aFormat[0].szName[0]), L"原画");
	return 1;
}

static int GetData(const wchar_t *szUrl, void **ppData, size_t *pSize)
{
	(void)szUrl;
	*ppData = NULL;
	*pSize = 0;
	return 0;//片单不提供封面
}

static void FreeData(void *pData)
{
	free(pData);
}

//************************************************************************************************//
//导出
//************************************************************************************************//
__declspec(dllexport) const SOURCEAPI *source_api(void)
{
	static const SOURCEAPI Api =
	{
		.nVersion = SOURCE_VERSION,
		.szName = LIST_NAME,
		.szDllVersion = LIST_VERSION,
		.pMatch = MatchText,
		.pParse = ParseText,
		.pPlay = PlayPart,
		.pSearch = SearchItem,
		.pGetData = GetData,
		.pFreeInfo = FreeInfo,
		.pFreeData = FreeData,
		.pInit = InitList,
		.nOrder = 100,
	};
	return &Api;
}

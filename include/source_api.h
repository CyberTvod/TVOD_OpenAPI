#pragma once
#include <stddef.h>
#include <wchar.h>

//************************************************************************************************//
//TVOD 来源插件接口
//每个来源对应一个 dll，部署于程序目录的 plugins 文件夹，由 TVOD.exe 自动加载。详细说明见 doc\插件开发文档.md
//dll 仅导出 source_api 一个函数，其余接口均通过其返回的函数表访问
//本文件为主程序与插件共用的二进制接口，向后兼容：使用旧版本文件编译的插件，在新版 TVOD 中无需重新编译即可使用
//修改规则：
//1. 已有的字段、常量、函数签名及其含义不得修改、删除或调整次序
//2. 新增字段和函数只能占用 aReserve 的开头部分，并相应缩短 aReserve，结构的大小和已有字段的位置保持不变
//3. 新增字段为 0 时，主程序的行为须与新增之前一致
//4. 每次新增后 SOURCE_VERSION 加 1
//************************************************************************************************//
#define SOURCE_VERSION 16
#define SOURCE_ENTRY "source_api"

#define SOURCE_TITLELEN 128
#define SOURCE_NAMELEN 64
#define SOURCE_IDLEN 128
#define SOURCE_MARKLEN 16
#define SOURCE_SCORELEN 8
#define SOURCE_URLLEN 2048
#define SOURCE_ERRORLEN 128
#define MAX_SOURCEFORMAT 16
#define SOURCE_QRLEN 512
#define SOURCE_KEYLEN 128
#define SOURCE_COVERLEN 512
#define SOURCE_CHATLEN 128

//搜索结果的类型，决定选中后的处理方式
#define ITEM_PARSE 0//由本插件的 pParse 解析
#define ITEM_TORRENT 1//磁力链接或种子文件，由 BT 引擎播放
#define ITEM_MEDIA 2//视频或音频文件地址，直接播放
#define ITEM_PAGE 3//网页地址，由识别该链接的插件播放；无插件识别时使用浏览器打开

//扫码登录状态
#define LOGIN_WAIT 0//等待扫码
#define LOGIN_SCANNED 1//已扫码，等待在手机上确认
#define LOGIN_OK 2//登录成功
#define LOGIN_EXPIRED 3//二维码已过期
#define LOGIN_FAILED 4//登录失败，原因写入 szError

//分集：多分段视频中的一段，或合集中的一个视频
typedef struct _EO_SOURCEPART
{
	wchar_t szTitle[SOURCE_TITLELEN];
	wchar_t szID[SOURCE_IDLEN];//分集标识，由插件定义，主程序原样传回
	wchar_t szMark[SOURCE_MARKLEN];//列表角标，例如 会员、试看；空字符串表示无
	int nDuration;//时长，秒
	long long aReserve[16];//预留，须为 0
}SOURCEPART, *PSOURCEPART;

//链接解析结果
typedef struct _EO_SOURCEINFO
{
	wchar_t szTitle[SOURCE_TITLELEN];
	wchar_t szOwner[SOURCE_NAMELEN];//发布者
	wchar_t szSeason[SOURCE_TITLELEN];//所属合集；空字符串表示不属于合集
	wchar_t szCover[SOURCE_URLLEN];//封面地址，通过 pGetData 获取
	int nDuration;//时长，秒
	PSOURCEPART pPart;
	int nPartNum;
	int nPart;//链接所指分集的序号，从 0 开始
	int bLive;//直播，16 版新增：无总时长，不可跳转和下载，中断后由主程序重新调用 pPlay 获取地址。应仅含一个分集，szID 为固定的直播间标识
	int nReserve;//预留，须为 0
	long long aReserve[15];//预留，须为 0
}SOURCEINFO, *PSOURCEINFO;

//搜索结果条目：单个视频或整部剧集
typedef struct _EO_SOURCEITEM
{
	wchar_t szTitle[SOURCE_TITLELEN];
	wchar_t szOwner[SOURCE_NAMELEN];
	wchar_t szMeta[SOURCE_NAMELEN];//播放量、日期等附加信息，直接显示
	wchar_t szLink[SOURCE_URLLEN];//内容由 nKind 决定
	wchar_t szCover[SOURCE_COVERLEN];//封面地址，通过 pGetData 获取
	wchar_t szMark[SOURCE_MARKLEN];//封面角标，例如 大会员；空字符串表示无
	int nDuration;//时长，秒；0 表示不显示
	wchar_t szScore[SOURCE_SCORELEN];//评分，直接显示；空字符串表示无
	int bPoster;//封面为竖版海报
	int bSeries;//包含多个分集，选中后先显示分集列表
	int nKind;//ITEM_PARSE、ITEM_TORRENT、ITEM_MEDIA 或 ITEM_PAGE
	long long aReserve[16];//预留，须为 0
}SOURCEITEM, *PSOURCEITEM;

//直播分区，16 版新增
typedef struct _EO_SOURCEAREA
{
	wchar_t szID[SOURCE_NAMELEN];//分区标识，由插件定义，主程序原样传给 pLiveList
	wchar_t szParent[SOURCE_NAMELEN];//上级分区的标识；空字符串表示一级分区
	wchar_t szName[SOURCE_NAMELEN];
	int bLogin;//登录后才显示，例如 关注
	int nReserve;//预留，须为 0
	long long aReserve[16];//预留，须为 0
}SOURCEAREA, *PSOURCEAREA;

//清晰度
typedef struct _EO_SOURCEFORMAT
{
	int nQuality;//清晰度编号，数值越大越清晰
	wchar_t szName[32];//显示名称
	int bOpen;//当前账号是否可播放
	long long aReserve[16];//预留，须为 0
}SOURCEFORMAT, *PSOURCEFORMAT;

//分集播放信息
typedef struct _EO_SOURCEPLAY
{
	wchar_t szVideo[SOURCE_URLLEN];//视频地址
	wchar_t szAudio[SOURCE_URLLEN];//独立音频地址；空字符串表示音频包含在视频地址中
	char szReferer[256];//请求头 Referer，UTF-8
	char szAgent[256];//请求头 User-Agent，UTF-8
	int nQuality;//实际返回的清晰度编号
	wchar_t szPreview[SOURCE_NAMELEN];//非空表示仅提供试看片段，内容为观看完整版的条件；试看内容不可下载
	long long lDeadline;//地址失效时间，Unix 时间戳（秒）；0 表示不失效
	SOURCEFORMAT aFormat[MAX_SOURCEFORMAT];//该分集的全部清晰度
	int nFormatNum;
	int bLiveEnd;//16 版新增：pPlay 返回 0 时有效，1 表示直播已结束，主程序不再重新连接；0 表示暂时失败，主程序将继续重试
	int nReserve;//预留，须为 0
	long long aReserve[15];//预留，须为 0
}SOURCEPLAY, *PSOURCEPLAY;

//账号信息
typedef struct _EO_SOURCEACCOUNT
{
	int bLogin;//是否已登录
	wchar_t szName[SOURCE_NAMELEN];//昵称
	wchar_t szLevel[SOURCE_NAMELEN];//会员类型或等级，直接显示
	long long aReserve[16];//预留，须为 0
}SOURCEACCOUNT, *PSOURCEACCOUNT;

//订阅来源的订阅地址
typedef struct _EO_SOURCESITE
{
	wchar_t szName[SOURCE_NAMELEN];
	wchar_t szUrl[SOURCE_URLLEN];//订阅地址，供用户编辑
	wchar_t szError[SOURCE_ERRORLEN];//最近一次搜索的错误信息；空字符串表示正常
	long long aReserve[16];//预留，须为 0
}SOURCESITE, *PSOURCESITE;

//下载状态，由主程序与插件共享并同时读写
//未完成的视频与音频文件名为 szWork 加以下后缀；须从文件头顺序写入，文件长度即已下载长度
#define SOURCE_PARTVIDEO L".video"
#define SOURCE_PARTAUDIO L".audio"
typedef struct _EO_SOURCEDOWN
{
	volatile long bStop;//主程序置 1 请求停止
	volatile long bYield;//主程序置 1 请求降速，优先保证播放
	volatile long bAudio;//音频为独立文件
	volatile long bMerge;//下载完成，正在合成
	volatile long nReady;//已下载部分可从头连续播放至的位置，毫秒
	volatile long long aSize[2];//视频、音频的总长度，字节；0 表示未知。续传时由主程序填入上次的值，不一致时须重新下载
	volatile long long aDone[2];//视频、音频的已下载长度，字节
	long long aReserve[16];//预留，须为 0
}SOURCEDOWN, *PSOURCEDOWN;

//增量返回搜索结果，适用于聚合多个站点的来源。每次须传入截至当前的完整结果，后一次替换前一次；pItem 的所有权转移给主程序，由其调用 pFreeData 释放
typedef void (*SOURCEPUSH)(void *pUser, PSOURCEITEM pItem, int nNum);

//弹幕接收，16 版新增
typedef struct _EO_SOURCECHAT
{
	volatile long bStop;//主程序置 1 请求停止
	int nReserve;//预留，须为 0
	void (*pPush)(void *pUser, const wchar_t *szText, unsigned int uColor);//提交一条弹幕。uColor 为 0xRRGGBB
	void *pUser;//调用 pPush 时原样传入
	long long aReserve[16];//预留，须为 0
}SOURCECHAT, *PSOURCECHAT;

//视频弹幕，16 版新增
typedef struct _EO_SOURCELINE
{
	wchar_t szText[SOURCE_CHATLEN];
	int nTime;//在视频中出现的位置，毫秒
	unsigned int uColor;//0xRRGGBB
	long long aReserve[4];//预留，须为 0
}SOURCELINE, *PSOURCELINE;

//涉及网络的函数为同步阻塞调用，主程序在后台线程中执行，可能并发调用
//返回 1 表示成功；返回 0 表示失败，并将可直接显示给用户的原因写入 szError（长度 SOURCE_ERRORLEN）
typedef struct _EO_SOURCEAPI
{
	int nVersion;//固定填写 SOURCE_VERSION。高于主程序接口版本的插件不予加载
	const wchar_t *szName;//来源名称，用于界面显示及记录关联，发布后不可变更
	const wchar_t *szDllVersion;//插件自身的版本号
	int (*pMatch)(const wchar_t *szText);//判断文本是否为本来源的链接，不得访问网络
	int (*pParse)(const wchar_t *szText, PSOURCEINFO *ppInfo, wchar_t *szError);//解析链接，结果由 pFreeInfo 释放
	int (*pPlay)(const wchar_t *szID, int nQuality, int nTry, PSOURCEPLAY pPlay, wchar_t *szError);//获取播放地址。nQuality 为 0 表示自动选择；nTry 为重试序号，应据此切换节点
	int (*pSearch)(const wchar_t *szKey, int nPage, PSOURCEITEM *ppItem, int *pNum, int *pMore, SOURCEPUSH pPush, void *pUser, wchar_t *szError);//关键词搜索。nPage 从 1 开始，*pMore 表示是否有下一页；结果由 pFreeData 释放。pPush 用于增量返回，可不使用，pUser 须原样传入。不支持搜索时填 NULL。订阅来源的 szKey 为已添加的订阅地址时，仅返回该订阅的最新内容
	int (*pGetData)(const wchar_t *szUrl, void **ppData, size_t *pSize);//获取封面图片数据，由 pFreeData 释放
	void (*pFreeInfo)(PSOURCEINFO pInfo);
	void (*pFreeData)(void *pData);
	void (*pInit)(const wchar_t *szDataDir);//加载后首先调用一次，szDataDir 为可写的数据目录。可为 NULL
	//扫码登录，不支持时以下四项均填 NULL。登录凭据由插件自行加密保存，不提供给主程序
	//nWay 为 pLoginWay 中的序号。二维码内容写入 szQr（长度 SOURCE_QRLEN）；仅有图片时通过 *ppImage 返回，由 pFreeData 释放。szKey（长度 SOURCE_KEYLEN）用于查询状态
	int (*pLoginStart)(int nWay, wchar_t *szQr, void **ppImage, size_t *pImage, wchar_t *szKey, wchar_t *szError);
	int (*pLoginCheck)(const wchar_t *szKey, int *pState, wchar_t *szError);
	int (*pAccount)(PSOURCEACCOUNT pAccount);//查询当前账号，无法获取时返回 0
	void (*pLogout)(void);//退出登录并清除已保存的凭据
	//下载分集至 szFile（mp4），完成后返回。nQuality 为明确的清晰度编号。未完成的数据保存于以 szWork 为前缀的文件，以相同参数再次调用时续传
	//完成返回 1；因 bStop 停止时返回 0 且 szError 为空字符串。不支持下载时填 NULL
	int (*pDownload)(const wchar_t *szID, int nQuality, const wchar_t *szWork, const wchar_t *szFile, PSOURCEDOWN pDown, wchar_t *szError);
	//订阅来源专用：搜索结果来自用户添加的订阅地址，nKind 不得为 ITEM_PARSE，pParse、pPlay、pFreeInfo 填 NULL。其他来源以下五项均填 NULL
	int (*pTorrent)(const wchar_t *szLink, wchar_t *szMagnet, void **ppData, size_t *pSize, wchar_t *szError);//获取种子文件，由 pFreeData 释放；站点重定向至磁力链接时写入 szMagnet（长度 SOURCE_URLLEN），*ppData 置 NULL
	int (*pSiteNum)(void);//订阅地址数量，列表由插件自行保存
	int (*pSite)(int nIndex, PSOURCESITE pSite);//读取第 nIndex 个订阅地址
	int (*pSiteAdd)(int nIndex, const wchar_t *szText, wchar_t *szError);//联网验证后保存。nIndex 为 -1 表示新增，否则替换对应项
	void (*pSiteDelete)(int nIndex);//删除第 nIndex 个订阅地址
	int nOrder;//排列次序，数值小者在前。30 以下保留给内置来源，插件须为 30 及以上
	const wchar_t *const *pLoginWay;//扫码方式名称，例如 微信、QQ，以 NULL 结尾；仅一种方式时可为 NULL
	int (*pPage)(const SOURCEINFO *pInfo, int nPart, wchar_t *szUrl);//生成第 nPart 集的网页地址并写入 szUrl（长度 SOURCE_URLLEN），不得访问网络；无对应网页时返回 0。可为 NULL
	//直播页，16 版新增。两个函数均提供时，主程序显示直播页，并将 szName 列入直播来源供用户选择；均可为 NULL
	int (*pLiveArea)(PSOURCEAREA *ppArea, int *pNum, wchar_t *szError);//获取全部分区，由 pFreeData 释放。按显示次序排列，首个 bLogin 为 0 的一级分区为默认分区
	int (*pLiveList)(const wchar_t *szArea, const wchar_t *szKey, int nPage, PSOURCEITEM *ppItem, int *pNum, int *pMore, wchar_t *szError);//获取一页正在直播的直播间，由 pFreeData 释放。szKey 非空时为搜索，忽略 szArea；nPage 从 1 开始；szLink 由本插件的 pParse 解析
	//直播弹幕，16 版新增，均可为 NULL。szID 为直播间的分集标识
	int (*pChat)(const wchar_t *szID, PSOURCECHAT pChat, wchar_t *szError);//接收弹幕，直至 bStop 置 1 或连接中断时返回。曾成功连接返回 1；主程序在中断后重新调用
	int (*pChatSend)(const wchar_t *szID, const wchar_t *szText, wchar_t *szError);//以当前账号发送一条弹幕
	//视频弹幕，16 版新增，可为 NULL。获取包含 nTime（毫秒）的一段弹幕，由 pFreeData 释放，次序不限。*pFrom 至 *pTo（毫秒，不含）为该段覆盖的时间范围，不得短于 1 秒；该段没有弹幕时返回 1，并将 *pNum 置 0
	int (*pDanmaku)(const wchar_t *szID, int nTime, PSOURCELINE *ppLine, int *pNum, int *pFrom, int *pTo, wchar_t *szError);
	void *aReserve[27];//预留，须为 NULL
}SOURCEAPI, *PSOURCEAPI;

typedef const SOURCEAPI *(*SOURCEENTRY)(void);

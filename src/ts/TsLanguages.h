#pragma once

struct TSLanguage;

// 按语法名（"c"/"cpp"/"python"...）取 tree-sitter 语法；未知返回 NULL。
// 语法是运行时从 grammars/ts-<name>.dll 加载的，dll 缺失时返回 NULL。
const TSLanguage *TsFindLanguage(const char *pszName);

// 该语言的语法 dll 是否可用（不可用时调用方应降级为纯文本）
bool TsIsLanguageAvailable(const char *pszName);

// 按语法名取内嵌的 highlights.scm 内容；未知返回 NULL
const char *TsFindQuery(const char *pszName);

// 已注册的语法数量 / 名称（用于「支持的语言」自检）
int         TsGetLanguageCount();
const char *TsGetLanguageName(int nIndex);

// ts_bench.c —— 量一下 tree-sitter 在大文件上的整篇解析开销
// 只做基准测试，不参与正式构建。
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include <tree_sitter/api.h>

// 语法已经改成 dll，运行时加载（不再静态链接 parser.obj）
typedef const TSLanguage *(*PFN_TS_LANG)(void);

static PFN_TS_LANG LoadGrammar(const char *pszDll, const char *pszFunc)
{
    HMODULE h = LoadLibraryA(pszDll);
    if (!h)
        return NULL;
    return (PFN_TS_LANG)(void *)GetProcAddress(h, pszFunc);
}

static char *ReadAll(const char *path, long *pLen)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)n + 1);
    if (fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        fclose(f);
        free(buf);
        return NULL;
    }
    buf[n] = 0;
    fclose(f);
    *pLen = n;
    return buf;
}

static int CountNodes(TSNode node)
{
    int n = 1;
    uint32_t c = ts_node_named_child_count(node);
    for (uint32_t i = 0; i < c; i++)
        n += CountNodes(ts_node_named_child(node, i));
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        printf("usage: ts_bench <file.cpp> [repeat]\n");
        return 1;
    }
    int nRepeat = (argc >= 3) ? atoi(argv[2]) : 3;
    if (nRepeat < 1)
        nRepeat = 1;

    long nLen = 0;
    char *pText = ReadAll(argv[1], &nLen);
    if (!pText)
    {
        printf("cannot read %s\n", argv[1]);
        return 1;
    }

    // 第三个参数：c / cpp，默认 cpp；dll 从 exe 旁边的 grammars 目录加载
    const int bUseC = (argc >= 4 && strcmp(argv[3], "c") == 0);
    PFN_TS_LANG pfn = bUseC ? LoadGrammar("grammars/ts-c.dll", "tree_sitter_c")
                            : LoadGrammar("grammars/ts-cpp.dll", "tree_sitter_cpp");
    if (!pfn)
    {
        printf("cannot load grammar dll (run from build/bin)\n");
        return 1;
    }

    TSParser *pParser = ts_parser_new();
    ts_parser_set_language(pParser, pfn());

    // 预热一次，避免首次分配影响计时
    TSTree *pWarm = ts_parser_parse_string(pParser, NULL, pText, (uint32_t)nLen);
    int     nNodes = CountNodes(ts_tree_root_node(pWarm));
    ts_tree_delete(pWarm);

    LARGE_INTEGER freq, t0, t1;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    for (int i = 0; i < nRepeat; i++)
    {
        TSTree *pTree = ts_parser_parse_string(pParser, NULL, pText, (uint32_t)nLen);
        if (!pTree)
        {
            printf("parse failed\n");
            return 1;
        }
        ts_tree_delete(pTree);
    }
    QueryPerformanceCounter(&t1);

    double msTotal = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
    printf("%-18s %8.2f MB  parse %7.2f ms   nodes %8d\n", argv[1], nLen / 1048576.0,
           msTotal / nRepeat, nNodes);

    ts_parser_delete(pParser);
    free(pText);
    return 0;
}

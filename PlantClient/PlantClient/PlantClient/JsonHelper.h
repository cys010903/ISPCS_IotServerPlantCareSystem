#pragma once
#include <afxstr.h>

inline CString ExtractJsonObject(const CString& src, int index = 0)
{
    int count = 0;
    int start = -1;
    int depth = 0;

    for (int i = 0; i < src.GetLength(); ++i)
    {
        if (src[i] == _T('{'))
        {
            if (depth == 0)
            {
                if (count == index) start = i;
                count++;
            }
            depth++;
        }
        else if (src[i] == _T('}'))
        {
            depth--;
            if (depth == 0 && start != -1)
            {
                return src.Mid(start, i - start + 1);
            }
        }
    }
    return _T("");
}

inline CString ExtractJsonValue(const CString& src, const CString& key, int index = 0)
{
    CString target = src;
    if (index > 0)
        target = ExtractJsonObject(src, index);

    CString pattern = _T("\"") + key + _T("\":");
    int start = target.Find(pattern);
    if (start == -1) return _T("");

    start += pattern.GetLength();

    while (start < target.GetLength() &&
        (target[start] == _T(' ') || target[start] == _T('\r') || target[start] == _T('\n')))
    {
        start++;
    }

    if (start < target.GetLength() && target[start] == _T('\"'))
    {
        start++;
        int end = target.Find(_T("\""), start);
        if (end == -1) return _T("");
        return target.Mid(start, end - start);
    }
    else
    {
        int endComma = target.Find(_T(","), start);
        int endBrace = target.Find(_T("}"), start);
        int endBracket = target.Find(_T("]"), start);
        int end = -1;

        if (endComma == -1) end = endBrace;
        else if (endBrace == -1) end = endComma;
        else end = min(endComma, endBrace);

        if (endBracket != -1)
        {
            if (end == -1) end = endBracket;
            else end = min(end, endBracket);
        }

        if (end == -1) return _T("");
        CString value = target.Mid(start, end - start);
        value.Trim();
        return value;
    }
}
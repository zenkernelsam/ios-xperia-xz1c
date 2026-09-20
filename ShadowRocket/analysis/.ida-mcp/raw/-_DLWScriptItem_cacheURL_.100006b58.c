// -[DLWScriptItem cacheURL] @ 0x100006b58
id __cdecl -[DLWScriptItem cacheURL](DLWScriptItem *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  NSString *v4; // x19
  __int64 v5; // x0
  __int64 v6; // x1
  id v7; // x20
  void *v8; // x21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "dlw_md5String"));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("Library/Caches/script-%@"),
           v3));
  objc_release(v3);
  v7 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v5, v6));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "URLByAppendingPathComponent:", v4));
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}

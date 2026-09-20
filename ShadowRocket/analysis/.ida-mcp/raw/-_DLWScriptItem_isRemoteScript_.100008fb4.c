// -[DLWScriptItem isRemoteScript] @ 0x100008fb4
bool __cdecl -[DLWScriptItem isRemoteScript](DLWScriptItem *self, SEL a2)
{
  id v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
  v3 = (unsigned __int64)objc_msgSend(v2, "length") >= 8
    && (!strncasecmp((const char *)objc_msgSend(objc_retainAutorelease(v2), "UTF8String"), "https://", 8u)
     || !strncasecmp((const char *)objc_msgSend(objc_retainAutorelease(v2), "UTF8String"), "http://", 7u));
  objc_release(v2);
  return v3;
}

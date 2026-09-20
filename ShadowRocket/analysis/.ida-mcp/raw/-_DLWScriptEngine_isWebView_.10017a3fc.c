// -[DLWScriptEngine isWebView] @ 0x10017a3fc
bool __cdecl -[DLWScriptEngine isWebView](DLWScriptEngine *self, SEL a2)
{
  __int64 v3; // x0

  v3 = objc_opt_class(&OBJC_CLASS___DLWScriptWebKitEngine);
  return objc_opt_isKindOfClass(self, v3) & 1;
}

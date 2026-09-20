// -[DLWHTTP2ScriptHandler executeRewriteForResponse:withRewriteSet:] @ 0x10003c3cc
bool __cdecl -[DLWHTTP2ScriptHandler executeRewriteForResponse:withRewriteSet:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  id v6; // x0
  void *v7; // x20
  void *v8; // x22
  void *v9; // x23
  unsigned int v10; // w21

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = v6;
  if ( v6 && (unsigned int)objc_msgSend(v6, "isResponseEnabled") )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "toHTTPMessage"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "uuid"));
    v10 = (unsigned int)objc_msgSend(v7, "executeWithHTTPResponse:uuid:", v8, v9);
    objc_release(v9);
    if ( v10 )
      objc_msgSend(v5, "applyHTTPMessage:", v8);
    objc_release(v8);
  }
  else
  {
    LOBYTE(v10) = 1;
  }
  objc_release(v7);
  objc_release(v5);
  return v10;
}

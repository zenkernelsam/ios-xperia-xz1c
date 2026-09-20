// -[DLWHTTP2MitmSession shouldDeferCloseForResponseContext:] @ 0x1000f150c size=0x78
bool __cdecl -[DLWHTTP2MitmSession shouldDeferCloseForResponseContext:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  __int64 v5; // x20
  void *v6; // x20

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3 && ((unsigned int)objc_msgSend(v3, "endStreamSentToClient") & 1) == 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "pendingMessage"));
    objc_release(v6);
    if ( v6 )
      LOBYTE(v5) = 1;
    else
      v5 = (unsigned __int8)objc_msgSend(v4, "awaitingResponseSend");
  }
  else
  {
    LOBYTE(v5) = 0;
  }
  objc_release(v4);
  return v5;
}
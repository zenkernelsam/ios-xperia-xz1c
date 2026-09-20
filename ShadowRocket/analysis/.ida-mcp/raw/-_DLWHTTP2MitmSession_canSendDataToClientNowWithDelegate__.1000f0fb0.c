// -[DLWHTTP2MitmSession canSendDataToClientNowWithDelegate:] @ 0x1000f0fb0 size=0x6c
bool __cdecl -[DLWHTTP2MitmSession canSendDataToClientNowWithDelegate:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  unsigned __int8 v6; // w20

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    if ( (objc_opt_respondsToSelector(v4, "mitmSessionCanAcceptDataToClient:") & 1) != 0 )
      v6 = (unsigned __int8)objc_msgSend(v5, "mitmSessionCanAcceptDataToClient:", self);
    else
      v6 = 1;
  }
  else
  {
    v6 = 0;
  }
  objc_release(v5);
  return v6;
}
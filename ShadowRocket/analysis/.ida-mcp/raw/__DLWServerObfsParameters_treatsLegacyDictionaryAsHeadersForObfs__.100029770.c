// +[DLWServerObfsParameters treatsLegacyDictionaryAsHeadersForObfs:] @ 0x100029770
bool __cdecl +[DLWServerObfsParameters treatsLegacyDictionaryAsHeadersForObfs:](id a1, SEL a2, id a3)
{
  id v3; // x19
  unsigned __int8 v4; // w20

  v3 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("http")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("ws")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("h1")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("wss")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("httpupgrade")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("xhttp")) & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("grpc")) & 1) != 0 )
  {
    v4 = 1;
  }
  else
  {
    v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("websocket"));
  }
  objc_release(v3);
  return v4;
}

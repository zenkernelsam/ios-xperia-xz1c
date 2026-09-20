// -[DLWHTTP2Backend backendReadData:state:] @ 0x1001da478 size=0xc0
id __cdecl -[DLWHTTP2Backend backendReadData:state:](DLWHTTP2Backend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x21

  v6 = objc_retain(a3);
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
  *a4 = 0;
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    if ( !-[DLWUoTBackend parseWithBytes:length:](
            self,
            "parseWithBytes:length:",
            objc_msgSend(objc_retainAutorelease(v6), "bytes"),
            objc_msgSend(v6, "length")) )
    {
      v8 = 0;
      *a4 = 2;
      goto LABEL_7;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWUoTBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
  }
  else
  {
    v7 = objc_retain(v6);
  }
  v8 = v7;
LABEL_7:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
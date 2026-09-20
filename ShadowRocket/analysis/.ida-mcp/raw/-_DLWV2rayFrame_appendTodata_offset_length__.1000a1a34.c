// -[DLWV2rayFrame appendTodata:offset:length:] @ 0x1000a1a34
void __cdecl -[DLWV2rayFrame appendTodata:offset:length:](
        DLWV2rayFrame *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        unsigned __int64 a5)
{
  id v8; // x20
  NSData *v9; // x23
  __int16 v10; // [xsp+Ah] [xbp-36h] BYREF
  __int16 v11; // [xsp+Ch] [xbp-34h] BYREF
  __int16 v12; // [xsp+Eh] [xbp-32h] BYREF

  v8 = objc_retain(a3);
  if ( -[DLWV2rayFrame step](self, "step") )
  {
    v12 = 1024;
    objc_msgSend(v8, "appendBytes:length:", &v12, 2);
    v11 = bswap32(-[DLWV2rayFrame sessionId](self, "sessionId")) >> 16;
    objc_msgSend(v8, "appendBytes:length:", &v11, 2);
    objc_msgSend(v8, "appendBytes:length:", &self->_sessionStatus, 1);
    objc_msgSend(v8, "appendBytes:length:", &self->_option, 1);
  }
  v10 = bswap32(a5) >> 16;
  objc_msgSend(v8, "appendBytes:length:", &v10, 2);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
  objc_msgSend(v8, "appendBytes:length:", (char *)-[NSData bytes](objc_retainAutorelease(v9), "bytes") + a4, a5);
  objc_release(v9);
  -[DLWV2rayFrame setStep:](self, "setStep:", (char *)-[DLWV2rayFrame step](self, "step") + 1);
  objc_release(v8);
}

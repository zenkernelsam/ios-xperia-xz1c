// -[DLWV2raySession kcpSSLWriteData:streamId:] @ 0x100143608 size=0xf4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWV2raySession kcpSSLWriteData:streamId:](DLWV2raySession *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x21
  id v6; // x20
  NSMutableArray *v7; // x22
  NSNumber *v8; // x21
  unsigned __int64 v9; // x23
  __int64 v10; // [xsp+8h] [xbp-38h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v10 = 0;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession pendingIds](self, "pendingIds"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", v4));
  -[NSMutableArray addObject:](v7, "addObject:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = 0;
  do
  {
    if ( (unsigned int)OpenSSLWrite(
                         &self->kcpSSLRef->var0,
                         (__int64)objc_msgSend(objc_retainAutorelease(v6), "bytes") + v9,
                         (__int64)objc_msgSend(v6, "length") - v9,
                         &v10) )
      break;
    v9 += v10;
  }
  while ( v9 < (unsigned __int64)objc_msgSend(v6, "length") );
  objc_release(v6);
}
// -[DLWSSRelay decryptData:host:port:] @ 0x1000a7394
id __cdecl -[DLWSSRelay decryptData:host:port:](DLWSSRelay *self, SEL a2, id a3, id *a4, unsigned __int16 *a5)
{
  NSData *v8; // x19
  wa_shadowsocks_crypto_s *decryptor; // x0
  bool v10; // zf
  bool v11; // zf
  NSData *v12; // x20
  NSData *v13; // x20
  __int128 v15; // [xsp+0h] [xbp-60h] BYREF
  __int128 v16; // [xsp+10h] [xbp-50h]
  __int64 v17; // [xsp+20h] [xbp-40h]

  v8 = (NSData *)objc_retain(a3);
  -[DLWRelay setTotalReceive:](self, "setTotalReceive:", (char *)-[DLWRelay totalReceive](self, "totalReceive") + 1);
  if ( !-[NSData length](v8, "length") )
    goto LABEL_15;
  v17 = 0;
  v15 = 0u;
  v16 = 0u;
  sub_1000C1680(&v15, -[NSData bytes](objc_retainAutorelease(v8), "bytes", 0, 0), -[NSData length](v8, "length"));
  decryptor = self->decryptor;
  if ( decryptor
    && ((unsigned int)sub_10017B7B0((int)decryptor, (int)&v15) ? (v10 = (_QWORD)v16 == 0) : (v10 = 1),
        !v10 ? (v11 = v17 == 0) : (v11 = 1),
        v11)
    || -[DLWRelay readAddressWithBuffer:host:port:](self, "readAddressWithBuffer:host:port:", &v15, a4, a5) < 0
    || !(_QWORD)v16
    || !v17 )
  {
    sub_1000C153C(&v15);
LABEL_15:
    v13 = 0;
    goto LABEL_16;
  }
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:"));
  objc_release(v8);
  v8 = objc_retain(v12);
  v13 = v8;
LABEL_16:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v13);
}

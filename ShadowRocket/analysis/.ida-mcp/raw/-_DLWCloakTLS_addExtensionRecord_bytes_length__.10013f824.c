// -[DLWCloakTLS addExtensionRecord:bytes:length:] @ 0x10013f824
void __cdecl -[DLWCloakTLS addExtensionRecord:bytes:length:](
        DLWCloakTLS *self,
        SEL a2,
        void *a3,
        void *a4,
        unsigned __int64 a5)
{
  NSMutableData *v9; // x23
  NSMutableData *v10; // x22
  NSMutableData *v11; // x0
  NSMutableData *v12; // x21
  __int16 v13; // [xsp+Eh] [xbp-32h] BYREF

  v13 = bswap32(a5) >> 16;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", a3, 2);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v10, "appendBytes:length:", &v13, 2);
  objc_release(v10);
  if ( a5 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
    v12 = v11;
    if ( a4 )
      -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", a4, a5);
    else
      -[NSMutableData increaseLengthBy:](v11, "increaseLengthBy:", a5);
    objc_release(v12);
  }
}

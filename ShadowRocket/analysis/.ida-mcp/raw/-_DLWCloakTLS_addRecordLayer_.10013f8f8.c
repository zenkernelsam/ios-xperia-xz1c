// -[DLWCloakTLS addRecordLayer] @ 0x10013f8f8
void __cdecl -[DLWCloakTLS addRecordLayer](DLWCloakTLS *self, SEL a2)
{
  NSMutableData *v3; // x20
  unsigned int v4; // w21
  NSMutableData *v5; // x19
  __int16 v6; // [xsp+Bh] [xbp-25h] BYREF
  char v7; // [xsp+Dh] [xbp-23h]
  __int16 v8; // [xsp+Eh] [xbp-22h]

  v6 = 790;
  v7 = 1;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v4 = bswap32((unsigned int)-[NSMutableData length](v3, "length")) >> 16;
  objc_release(v3);
  v8 = v4;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData replaceBytesInRange:withBytes:length:](v5, "replaceBytesInRange:withBytes:length:", 0, 0, &v6, 5);
  objc_release(v5);
}

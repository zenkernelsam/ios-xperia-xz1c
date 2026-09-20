// -[DLWCloakTLS composeChromeExtensions] @ 0x10013fd28
void __cdecl -[DLWCloakTLS composeChromeExtensions](DLWCloakTLS *self, SEL a2)
{
  char v3; // w8
  NSMutableData *v4; // x21
  _BYTE *v5; // x20
  DLWCloakObfs *v6; // x21
  NSData *v7; // x22
  void *v8; // x23
  DLWCloakObfs *v9; // x24
  NSData *v10; // x25
  NSMutableData *v11; // x22
  _BYTE *v12; // x21
  char v13; // w8
  char v14; // w8
  DLWCloakObfs *v15; // x23
  NSData *v16; // x24
  void *v17; // x25
  DLWCloakObfs *v18; // x26
  NSData *v19; // x27
  char v20; // w8
  char v21; // w8
  char __buf; // [xsp+Eh] [xbp-92h] BYREF
  char v23; // [xsp+Fh] [xbp-91h]
  __int128 v24; // [xsp+10h] [xbp-90h] BYREF
  int v25; // [xsp+20h] [xbp-80h]

  arc4random_buf(&__buf, 1u);
  v3 = __buf;
  __buf &= 0xFu;
  v23 = (16 * v3) | 0xA;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &__buf, 0, 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v5 = -[NSMutableData length](v4, "length");
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sni](v6, "sni"));
  v8 = -[NSData bytes](objc_retainAutorelease(v7), "bytes");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sni](v9, "sni"));
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F898,
    v8,
    -[NSData length](v10, "length"));
  objc_release(v10);
  objc_release(v9);
  objc_release(v7);
  objc_release(v6);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F89B, 0, 0);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    "\xFF\x01",
    &unk_10055F89E,
    1);
  *(_QWORD *)&v24 = 0x17001D0000000800LL;
  WORD4(v24) = 6144;
  arc4random_buf((char *)&v24 + 2, 1u);
  v13 = BYTE2(v24);
  BYTE2(v24) &= 0xFu;
  BYTE3(v24) = (16 * v13) | 0xA;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8AE, &v24, 10);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8B1,
    &unk_10055F8B4,
    2);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8B7, 0, 0);
  *(_QWORD *)&v24 = 0x7468083268020C00LL;
  *(_QWORD *)((char *)&v24 + 6) = 0x312E312F70747468LL;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8BA, &v24, 14);
  BYTE4(v24) = 0;
  LODWORD(v24) = 1;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8BD, &v24, 5);
  v24 = xmmword_10055F90B;
  v25 = 16908550;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8E7, &v24, 20);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F91F, 0, 0);
  LOWORD(v24) = 10496;
  arc4random_buf((char *)&v24 + 2, 1u);
  v14 = BYTE2(v24);
  BYTE2(v24) &= 0xFu;
  BYTE3(v24) = (16 * v14) | 0xA;
  DWORD1(v24) = 256;
  WORD4(v24) = 29;
  BYTE10(v24) = 32;
  v15 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs x25519KeyShare](v15, "x25519KeyShare"));
  v17 = -[NSData bytes](objc_retainAutorelease(v16), "bytes");
  v18 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs x25519KeyShare](v18, "x25519KeyShare"));
  __memcpy_chk((char *)&v24 + 11, v17, -[NSData length](v19, "length"), 32);
  objc_release(v19);
  objc_release(v18);
  objc_release(v16);
  objc_release(v15);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8C0, &v24, 43);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8EA,
    "\x01\x01",
    2);
  *(_QWORD *)&v24 = 0x3030304039A9A0ALL;
  *(_DWORD *)((char *)&v24 + 7) = 16974339;
  arc4random_buf((char *)&v24 + 1, 1u);
  v20 = BYTE1(v24);
  BYTE1(v24) &= 0xFu;
  BYTE2(v24) = (16 * v20) | 0xA;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8CC, &v24, 11);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F92D,
    &unk_10055F97C,
    3);
  arc4random_buf(&__buf, 1u);
  v21 = __buf;
  __buf &= 0xFu;
  v23 = (16 * v21) | 0xA;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &__buf, &unk_10055F89E, 1);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8F0,
    0,
    v5 - v12 + 225);
}

// -[DLWCloakTLS composeFirefoxExtensions] @ 0x10013f98c
void __cdecl -[DLWCloakTLS composeFirefoxExtensions](DLWCloakTLS *self, SEL a2)
{
  DLWCloakObfs *v3; // x20
  NSData *v4; // x21
  void *v5; // x22
  DLWCloakObfs *v6; // x23
  NSData *v7; // x24
  DLWCloakObfs *v8; // x20
  NSData *v9; // x21
  void *v10; // x22
  DLWCloakObfs *v11; // x23
  NSData *v12; // x24
  DLWCloakObfs *v13; // x20
  NSData *v14; // x21
  __int128 v15; // [xsp+0h] [xbp-C0h] BYREF
  __int64 v16; // [xsp+10h] [xbp-B0h]
  int v17; // [xsp+26h] [xbp-9Ah]
  _BYTE v18[6]; // [xsp+2Ah] [xbp-96h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sni](v3, "sni"));
  v5 = -[NSData bytes](objc_retainAutorelease(v4), "bytes");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sni](v6, "sni"));
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F898,
    v5,
    -[NSData length](v7, "length"));
  objc_release(v7);
  objc_release(v6);
  objc_release(v4);
  objc_release(v3);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F89B, 0, 0);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    "\xFF\x01",
    &unk_10055F89E,
    1);
  *(_QWORD *)&v15 = 0x180017001D000C00LL;
  *(_QWORD *)((char *)&v15 + 6) = 0x101000119001800LL;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8AE, &v15, 14);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8B1,
    &unk_10055F8B4,
    2);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8B7, 0, 0);
  *(_QWORD *)&v15 = 0x7468083268020C00LL;
  *(_QWORD *)((char *)&v15 + 6) = 0x312E312F70747468LL;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8BA, &v15, 14);
  BYTE4(v15) = 0;
  LODWORD(v15) = 1;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8BD, &v15, 5);
  LODWORD(v15) = 486566144;
  WORD2(v15) = 0x2000;
  v17 = 1090524928;
  arc4random_buf(v18, 0x41u);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs x25519KeyShare](v8, "x25519KeyShare"));
  v10 = -[NSData bytes](objc_retainAutorelease(v9), "bytes");
  v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs x25519KeyShare](v11, "x25519KeyShare"));
  __memcpy_chk((char *)&v15 + 6, v10, -[NSData length](v12, "length"), 101);
  objc_release(v12);
  objc_release(v11);
  objc_release(v9);
  objc_release(v8);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8C0, &v15, 107);
  *(_QWORD *)&v15 = 0x302030303040308LL;
  BYTE8(v15) = 1;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8CC, &v15, 9);
  v15 = xmmword_10055F8CF;
  v16 = 0x102030201060105LL;
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8E7, &v15, 24);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8EA,
    "\x01\x01",
    2);
  -[DLWCloakTLS addExtensionRecord:bytes:length:](self, "addExtensionRecord:bytes:length:", &unk_10055F8ED, "@\x01", 2);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sni](v13, "sni"));
  -[DLWCloakTLS addExtensionRecord:bytes:length:](
    self,
    "addExtensionRecord:bytes:length:",
    &unk_10055F8F0,
    0,
    163 - -[NSData length](v14, "length"));
  objc_release(v14);
  objc_release(v13);
}

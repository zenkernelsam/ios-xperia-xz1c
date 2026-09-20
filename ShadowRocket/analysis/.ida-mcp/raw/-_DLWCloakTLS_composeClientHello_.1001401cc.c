// -[DLWCloakTLS composeClientHello] @ 0x1001401cc
id __cdecl -[DLWCloakTLS composeClientHello](DLWCloakTLS *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSMutableData *v4; // x20
  NSMutableData *v5; // x20
  NSMutableData *v6; // x20
  DLWCloakObfs *v7; // x21
  NSData *v8; // x22
  NSMutableData *v9; // x20
  NSMutableData *v10; // x20
  DLWCloakObfs *v11; // x21
  NSData *v12; // x22
  DLWCloakObfs *v13; // x20
  NSMutableData *v14; // x0
  NSMutableData *v15; // x20
  NSMutableData *v16; // x0
  NSMutableData *v17; // x20
  __int64 v18; // x3
  char v19; // w8
  NSMutableData *v20; // x20
  NSMutableData *v21; // x20
  NSMutableData *v22; // x20
  NSMutableData *v23; // x21
  char *v24; // x20
  DLWCloakObfs *v25; // x21
  unsigned int v26; // w22
  NSMutableData *v27; // x21
  unsigned int v28; // w22
  NSMutableData *v29; // x21
  _OWORD v31[2]; // [xsp+0h] [xbp-50h] BYREF
  __int64 v32; // [xsp+20h] [xbp-30h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", "\x01", 1);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v4, "appendBytes:length:", &unk_10055F980, 3);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v5, "appendBytes:length:", "\x03\x03", 2);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs random](v7, "random"));
  -[NSMutableData appendData:](v6, "appendData:", v8);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", " ", 1);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sessionId](v11, "sessionId"));
  -[NSMutableData appendData:](v10, "appendData:", v12);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  LODWORD(v11) = -[DLWCloakObfs usingFirefox](v13, "usingFirefox");
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v15 = v14;
  if ( (_DWORD)v11 )
  {
    -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", &unk_10055F930, 2);
    objc_release(v15);
    LODWORD(v32) = 167785728;
    v16 = objc_retainAutoreleasedReturnValue(
            -[DLWCloakTLS data](
              self,
              "data",
              0x2BC0021303130113LL,
              0x2CC0A8CCA9CC2FC0LL,
              0x13C009C00AC030C0LL,
              0x2F003900330014C0LL,
              v32));
    v17 = v16;
    v18 = 36;
  }
  else
  {
    -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", (char *)&a5[1] + 1, 2);
    objc_release(v15);
    v31[0] = xmmword_10055F95A;
    v31[1] = xmmword_10055F96A;
    LOWORD(v32) = 2560;
    arc4random_buf(v31, 1u);
    v19 = v31[0];
    LOBYTE(v31[0]) &= 0xFu;
    BYTE1(v31[0]) = (16 * v19) | 0xA;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data", *(_QWORD *)&v31[0]));
    v17 = v16;
    v18 = 34;
  }
  -[NSMutableData appendBytes:length:](v16, "appendBytes:length:", v31, v18);
  objc_release(v17);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v20, "appendBytes:length:", "\x01", 1);
  objc_release(v20);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v21, "appendBytes:length:", &unk_10055F89E, 1);
  objc_release(v21);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  -[NSMutableData appendBytes:length:](v22, "appendBytes:length:", &unk_10055F898, 2);
  objc_release(v22);
  v23 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v24 = -[NSMutableData length](v23, "length");
  objc_release(v23);
  v25 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS obfs](self, "obfs"));
  v26 = -[DLWCloakObfs usingFirefox](v25, "usingFirefox");
  objc_release(v25);
  if ( v26 )
    -[DLWCloakTLS composeFirefoxExtensions](self, "composeFirefoxExtensions");
  else
    -[DLWCloakTLS composeChromeExtensions](self, "composeChromeExtensions");
  v27 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data"));
  v28 = bswap32((unsigned int)-[NSMutableData length](v27, "length") - (_DWORD)v24) >> 16;
  objc_release(v27);
  LOWORD(v31[0]) = v28;
  v29 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data", *(_QWORD *)&v31[0]));
  -[NSMutableData replaceBytesInRange:withBytes:length:](
    v29,
    "replaceBytesInRange:withBytes:length:",
    v24 - 2,
    2,
    v31,
    2);
  objc_release(v29);
  -[DLWCloakTLS addRecordLayer](self, "addRecordLayer");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWCloakTLS data](self, "data")));
}

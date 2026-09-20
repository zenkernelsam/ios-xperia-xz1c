// +[MF_Base64Codec dataFromBase64String:] @ 0x10017bde8
id __cdecl +[MF_Base64Codec dataFromBase64String:](id a1, SEL a2, id a3)
{
  id v3; // x22
  void *v4; // x19
  void *v5; // x21
  unsigned __int8 *v6; // x23
  char *v7; // x0
  char *v8; // x24
  void *v9; // x22
  _BYTE *v10; // x0
  __int64 v11; // x22
  __int64 v12; // x8
  unsigned int v13; // t1
  int v14; // w11
  unsigned __int8 v15; // w12
  _BYTE *v16; // x13
  unsigned __int8 v17; // w11
  unsigned __int8 v18; // w9
  _BYTE *v19; // x10
  char v21; // [xsp+Ch] [xbp-34h]
  unsigned __int8 v22; // [xsp+Dh] [xbp-33h]
  unsigned __int8 v23; // [xsp+Eh] [xbp-32h]
  char v24; // [xsp+Fh] [xbp-31h]

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("="), &stru_100735290));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dataUsingEncoding:", 1));
  v6 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  v7 = (char *)objc_msgSend(v5, "length");
  v8 = v7;
  if ( (unsigned __int64)v7 < 0xFFFFFFFFFFFFFFFCLL )
  {
    v10 = malloc(3 * ((unsigned __int64)(v7 + 3) >> 2));
    if ( v10 )
    {
      v11 = 0;
      if ( v8 )
      {
        v12 = 0;
        do
        {
          v13 = *v6++;
          v14 = byte_10055FC30[v13];
          if ( v14 != 255 )
          {
            *(&v21 + v12++) = v14;
            if ( v12 == 4 )
            {
              v12 = 0;
              v15 = v22;
              v16 = &v10[v11];
              *v16 = (v22 >> 4) | (4 * v21);
              v17 = v23;
              v16[1] = (v23 >> 2) | (16 * v15);
              v16[2] = v24 | (v17 << 6);
              v11 += 3;
            }
          }
          --v8;
        }
        while ( v8 );
        if ( v12 == 2 )
        {
          v10[v11++] = (v22 >> 4) | (4 * v21);
        }
        else if ( v12 == 3 )
        {
          v18 = v22;
          v19 = &v10[v11];
          *v19 = (v22 >> 4) | (4 * v21);
          v19[1] = (v23 >> 2) | (16 * v18);
          v11 += 2;
        }
      }
      v9 = objc_msgSend(
             objc_alloc((Class)&OBJC_CLASS___NSData),
             "initWithBytesNoCopy:length:freeWhenDone:",
             v10,
             v11,
             1);
    }
    else
    {
      v9 = 0;
    }
    objc_release(v5);
  }
  else
  {
    objc_release(v5);
    v9 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}

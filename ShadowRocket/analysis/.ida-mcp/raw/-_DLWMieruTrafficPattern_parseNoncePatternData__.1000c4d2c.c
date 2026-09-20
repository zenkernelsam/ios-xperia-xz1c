// -[DLWMieruTrafficPattern parseNoncePatternData:] @ 0x1000c4d2c
bool __cdecl -[DLWMieruTrafficPattern parseNoncePatternData:](DLWMieruTrafficPattern *self, SEL a2, id a3)
{
  id v4; // x19
  _BYTE *v5; // x22
  unsigned __int64 v6; // x27
  char *v7; // x23
  void *v8; // x0
  __int64 v9; // x21
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x8
  char *v12; // x25
  unsigned __int64 v13; // x28
  unsigned __int64 v14; // x10
  unsigned __int64 v15; // x20
  char v16; // w10
  bool v17; // w24
  bool v18; // cc
  unsigned __int64 v19; // x26
  __int64 v20; // x23
  void *v22; // x0
  unsigned __int64 v23; // x8
  unsigned __int64 v24; // x23
  void *v25; // x0
  unsigned __int64 v26; // x8
  __int64 v27; // x2
  char v28; // t1
  NSData *v29; // x24
  id v30; // x0
  void *v31; // x25
  char *v33; // [xsp+0h] [xbp-70h]
  DLWMieruTrafficPattern *v34; // [xsp+8h] [xbp-68h]
  id v35; // [xsp+10h] [xbp-60h]
  unsigned __int64 v36; // [xsp+18h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v35 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  if ( objc_msgSend(v4, "length") )
  {
    v6 = 0;
    v7 = v5 + 1;
    v33 = v5 + 1;
    v34 = self;
    do
    {
      v8 = objc_msgSend(v4, "length", v33);
      if ( v6 >= (unsigned __int64)v8 )
      {
LABEL_56:
        v17 = 0;
        goto LABEL_54;
      }
      v9 = 0;
      v10 = 0;
      v11 = 0;
      v12 = &v7[v6];
      v13 = v6 + 2;
      v14 = v6;
      while ( 1 )
      {
        v15 = v14 + 1;
        v16 = v5[v14];
        v11 |= (unsigned __int64)(v16 & 0x7F) << v10;
        if ( (v16 & 0x80) == 0 )
          break;
        v17 = 0;
        if ( v15 < (unsigned __int64)v8 )
        {
          ++v9;
          ++v12;
          ++v13;
          v14 = v15;
          v18 = v10 > 0x38;
          v10 += 7LL;
          if ( !v18 )
            continue;
        }
        goto LABEL_54;
      }
      v36 = v15;
      v19 = v11 >> 3;
      v20 = v11 & 7;
      if ( (v11 & 7) != 0 )
      {
        if ( (_DWORD)v19 != 5 || (_DWORD)v20 != 2 )
        {
LABEL_31:
          if ( !(unsigned int)sub_1000C4A24(v5, objc_msgSend(v4, "length"), &v36, v20) )
            goto LABEL_56;
          v13 = v36;
LABEL_33:
          self = v34;
          goto LABEL_40;
        }
        v22 = objc_msgSend(v4, "length");
        if ( v15 >= (unsigned __int64)v22 )
          goto LABEL_56;
        v23 = 0;
        v24 = 0;
        while ( 1 )
        {
          v24 |= (unsigned __int64)(v5[v6 + 1 + v9] & 0x7F) << v23;
          if ( (v5[v6 + 1 + v9] & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v6 + v9 + 2 < (unsigned __int64)v22 )
          {
            ++v9;
            v18 = v23 > 0x38;
            v23 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_54;
        }
        if ( v24 > (unsigned __int64)objc_msgSend(v4, "length") + -v9 - v6 - 2 )
          goto LABEL_56;
        v29 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v5[v6 + 2 + v9], v24));
        self = v34;
        v30 = objc_retainAutoreleasedReturnValue(-[DLWMieruTrafficPattern dataFromHexStringData:](v34, "dataFromHexStringData:", v29));
        v31 = v30;
        if ( !v30 || (unsigned __int64)objc_msgSend(v30, "length") > 0xC )
        {
          objc_release(v31);
          objc_release(v29);
          goto LABEL_56;
        }
        if ( objc_msgSend(v31, "length") )
          objc_msgSend(v35, "addObject:", v31);
        v13 = v6 + v9 + v24 + 2;
        v36 = v13;
        objc_release(v31);
        objc_release(v29);
      }
      else
      {
        if ( (unsigned int)(v19 - 1) > 3 )
          goto LABEL_31;
        v25 = objc_msgSend(v4, "length");
        if ( v15 >= (unsigned __int64)v25 )
          goto LABEL_56;
        v26 = 0;
        v27 = 0;
        while ( 1 )
        {
          v28 = *v12++;
          v27 |= (unsigned __int64)(v28 & 0x7F) << v26;
          if ( (v28 & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v13 < (unsigned __int64)v25 )
          {
            ++v13;
            v18 = v26 > 0x38;
            v26 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_54;
        }
        v36 = v13;
        if ( (int)v19 <= 2 )
        {
          if ( (_DWORD)v19 == 1 )
          {
            self = v34;
            -[DLWMieruTrafficPattern setNonceType:](v34, "setNonceType:", v27);
            -[DLWMieruTrafficPattern setNonceTypeSet:](v34, "setNonceTypeSet:", 1);
            goto LABEL_40;
          }
          if ( (_DWORD)v19 == 2 )
          {
            self = v34;
            -[DLWMieruTrafficPattern setNonceApplyToAllUDPPackets:](v34, "setNonceApplyToAllUDPPackets:", v27 != 0);
            -[DLWMieruTrafficPattern setNonceApplyToAllUDPPacketsSet:](v34, "setNonceApplyToAllUDPPacketsSet:", 1);
            goto LABEL_40;
          }
          goto LABEL_33;
        }
        if ( (_DWORD)v19 == 3 )
        {
          if ( (unsigned int)v27 > 0xC )
            goto LABEL_56;
          self = v34;
          -[DLWMieruTrafficPattern setNonceMinLength:](v34, "setNonceMinLength:", v27 & 0xF);
          -[DLWMieruTrafficPattern setNonceMinLengthSet:](v34, "setNonceMinLengthSet:", 1);
        }
        else
        {
          if ( (_DWORD)v19 != 4 )
            goto LABEL_33;
          self = v34;
          if ( (unsigned int)v27 > 0xC )
            goto LABEL_56;
          -[DLWMieruTrafficPattern setNonceMaxLength:](v34, "setNonceMaxLength:", v27 & 0xF);
          -[DLWMieruTrafficPattern setNonceMaxLengthSet:](v34, "setNonceMaxLengthSet:", 1);
        }
      }
LABEL_40:
      v6 = v13;
      v7 = v33;
    }
    while ( v13 < (unsigned __int64)objc_msgSend(v4, "length") );
  }
  -[DLWMieruTrafficPattern setNonceCustomPrefixes:](self, "setNonceCustomPrefixes:", v35);
  v17 = 1;
LABEL_54:
  objc_release(v35);
  objc_release(v4);
  return v17;
}

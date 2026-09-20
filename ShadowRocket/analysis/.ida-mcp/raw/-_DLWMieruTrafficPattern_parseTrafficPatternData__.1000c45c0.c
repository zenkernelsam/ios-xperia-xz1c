// -[DLWMieruTrafficPattern parseTrafficPatternData:] @ 0x1000c45c0
bool __cdecl -[DLWMieruTrafficPattern parseTrafficPatternData:](DLWMieruTrafficPattern *self, SEL a2, id a3)
{
  id v4; // x19
  _BYTE *v5; // x21
  unsigned __int64 v6; // x26
  char *v7; // x24
  void *v8; // x0
  __int64 v9; // x27
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x8
  char *v12; // x28
  unsigned __int64 v13; // x23
  unsigned __int64 v14; // x10
  unsigned __int64 v15; // x25
  char v16; // w10
  bool v17; // w22
  bool v18; // cc
  char *v19; // x20
  unsigned __int64 v20; // x24
  __int64 v21; // x22
  void *v25; // x0
  void *v27; // x0
  __int64 v28; // x8
  unsigned __int64 v29; // x9
  __int64 v30; // x2
  unsigned __int64 v31; // x25
  void *v32; // x0
  unsigned __int64 v33; // x9
  __int64 v34; // x8
  char v35; // t1
  void *v36; // x0
  unsigned __int64 v37; // x8
  unsigned __int64 v38; // x23
  unsigned __int64 v39; // x8
  NSData *v40; // x22
  unsigned __int64 v41; // x21
  DLWMieruTrafficPattern *v43; // [xsp+0h] [xbp-60h]
  unsigned __int64 v44; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  if ( objc_msgSend(v4, "length") )
  {
    v6 = 0;
    v7 = v5 + 1;
    do
    {
      v8 = objc_msgSend(v4, "length");
      if ( v6 >= (unsigned __int64)v8 )
        goto LABEL_68;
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
        goto LABEL_70;
      }
      v43 = self;
      v44 = v15;
      v19 = v7;
      v20 = v11 >> 3;
      v21 = v11 & 7;
      if ( (unsigned int)(v11 >> 3) == 1 && (_DWORD)v21 == 0 )
      {
        v27 = objc_msgSend(v4, "length");
        if ( v15 >= (unsigned __int64)v27 )
          goto LABEL_68;
        v7 = v19;
        v28 = 0;
        v29 = 0;
        v30 = 0;
        self = v43;
        while ( 1 )
        {
          v31 = v13 + v28;
          v30 |= (unsigned __int64)(v12[v28] & 0x7F) << v29;
          if ( (v12[v28] & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v31 < (unsigned __int64)v27 )
          {
            ++v28;
            v18 = v29 > 0x38;
            v29 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_70;
        }
        v44 = v13 + v28;
        -[DLWMieruTrafficPattern setSeed:](v43, "setSeed:", v30);
        -[DLWMieruTrafficPattern setSeedSet:](v43, "setSeedSet:", 1);
        v13 = v31;
        goto LABEL_64;
      }
      if ( (_DWORD)v20 == 2 && (_DWORD)v21 == 0 )
      {
        v32 = objc_msgSend(v4, "length");
        if ( v15 >= (unsigned __int64)v32 )
          goto LABEL_68;
        v33 = 0;
        v34 = 0;
        v7 = v19;
        self = v43;
        while ( 1 )
        {
          v35 = *v12++;
          v34 |= (unsigned __int64)(v35 & 0x7F) << v33;
          if ( (v35 & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v13 < (unsigned __int64)v32 )
          {
            ++v13;
            v18 = v33 > 0x38;
            v33 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_70;
        }
        v44 = v13;
        -[DLWMieruTrafficPattern setUnlockAll:](v43, "setUnlockAll:", v34 != 0);
        -[DLWMieruTrafficPattern setUnlockAllSet:](v43, "setUnlockAllSet:", 1);
        goto LABEL_64;
      }
      if ( (_DWORD)v20 == 3 && (_DWORD)v21 == 2 )
      {
        v36 = objc_msgSend(v4, "length");
        if ( v15 >= (unsigned __int64)v36 )
          goto LABEL_68;
        v37 = 0;
        v38 = 0;
        v7 = v19;
        self = v43;
        while ( 1 )
        {
          v38 |= (unsigned __int64)(v5[v6 + 1 + v9] & 0x7F) << v37;
          if ( (v5[v6 + 1 + v9] & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v6 + v9 + 2 < (unsigned __int64)v36 )
          {
            ++v9;
            v18 = v37 > 0x38;
            v37 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_70;
        }
        if ( v38 > (unsigned __int64)objc_msgSend(v4, "length") + -v9 - v6 - 2 )
          goto LABEL_68;
        v40 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  &v5[v6 + 2 + v9],
                  v38,
                  0));
        -[DLWMieruTrafficPattern setTcpFragmentSet:](v43, "setTcpFragmentSet:", 1);
        if ( !-[DLWMieruTrafficPattern parseTCPFragmentData:](v43, "parseTCPFragmentData:", v40) )
        {
LABEL_71:
          objc_release(v40);
          goto LABEL_68;
        }
      }
      else
      {
        v25 = objc_msgSend(v4, "length");
        if ( (_DWORD)v20 != 4 || (_DWORD)v21 != 2 )
        {
          if ( !(unsigned int)sub_1000C4A24(v5, v25, &v44, v21) )
            goto LABEL_68;
          v7 = v19;
          self = v43;
          v13 = v44;
          goto LABEL_64;
        }
        if ( v15 >= (unsigned __int64)v25 )
          goto LABEL_68;
        v7 = v19;
        v39 = 0;
        v38 = 0;
        self = v43;
        while ( 1 )
        {
          v38 |= (unsigned __int64)(v5[v6 + 1 + v9] & 0x7F) << v39;
          if ( (v5[v6 + 1 + v9] & 0x80) == 0 )
            break;
          v17 = 0;
          if ( v6 + v9 + 2 < (unsigned __int64)v25 )
          {
            ++v9;
            v18 = v39 > 0x38;
            v39 += 7LL;
            if ( !v18 )
              continue;
          }
          goto LABEL_70;
        }
        if ( v38 > (unsigned __int64)objc_msgSend(v4, "length") + -v9 - v6 - 2 )
          goto LABEL_68;
        v40 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  &v5[v6 + 2 + v9],
                  v38,
                  0));
        -[DLWMieruTrafficPattern setNonceSet:](v43, "setNonceSet:", 1);
        if ( !-[DLWMieruTrafficPattern parseNoncePatternData:](v43, "parseNoncePatternData:", v40) )
          goto LABEL_71;
      }
      v13 = v6 + v9 + v38 + 2;
      v44 = v13;
      objc_release(v40);
LABEL_64:
      v6 = v13;
    }
    while ( v13 < (unsigned __int64)objc_msgSend(v4, "length", v43, v44) );
  }
  if ( -[DLWMieruTrafficPattern nonceMinLengthSet](self, "nonceMinLengthSet")
    && -[DLWMieruTrafficPattern nonceMaxLengthSet](self, "nonceMaxLengthSet")
    && (v41 = -[DLWMieruTrafficPattern nonceMinLength](self, "nonceMinLength"),
        v41 > -[DLWMieruTrafficPattern nonceMaxLength](self, "nonceMaxLength")) )
  {
LABEL_68:
    v17 = 0;
  }
  else
  {
    -[DLWMieruTrafficPattern applyEffectiveTrafficPattern](self, "applyEffectiveTrafficPattern");
    v17 = 1;
  }
LABEL_70:
  objc_release(v4);
  return v17;
}

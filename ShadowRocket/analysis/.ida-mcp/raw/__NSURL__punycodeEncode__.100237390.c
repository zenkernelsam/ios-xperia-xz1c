// +[NSURL _punycodeEncode:] @ 0x100237390
id __cdecl +[NSURL _punycodeEncode:](id a1, SEL a2, id a3)
{
  id v3; // x19
  unsigned __int64 v4; // x0
  unsigned __int64 v5; // x21
  void *v6; // x0
  void *v7; // x20
  unsigned __int64 v8; // x22
  unsigned __int64 v9; // x24
  int v10; // w23
  unsigned int v11; // w0
  __int64 v12; // x21
  __int64 i; // x22
  unsigned int v14; // w0
  unsigned __int64 v15; // x8
  id v16; // x20
  __int64 v18; // x17
  unsigned __int64 v19; // x4
  unsigned int v20; // w3
  unsigned int v21; // w2
  char v22; // w1
  __int64 v23; // x5
  unsigned int v24; // w0
  unsigned int v25; // w6
  unsigned int v26; // w7
  unsigned __int64 v27; // x5
  __int64 v28; // x3
  unsigned __int64 v29; // x4
  unsigned int v30; // w5
  unsigned int v31; // w5
  unsigned __int64 v32; // x26
  unsigned __int64 v33; // x7
  __int64 v34; // x5
  __int64 v35; // x22
  unsigned int v36; // w25
  int v37; // w5
  unsigned __int64 v38; // x27
  unsigned int v39; // w5
  char v40; // w26
  char v41; // w26
  unsigned int v42; // w17
  char v43; // w17
  unsigned __int64 v44; // x17
  unsigned __int64 v45; // x2
  int v46; // w6
  unsigned __int64 v47; // x17
  unsigned __int64 v48; // x1
  NSString *v49; // x21
  _BYTE v50[1024]; // [xsp+8h] [xbp-458h] BYREF

  v3 = objc_retain(objc_retain(a3));
  v4 = (unsigned __int64)objc_msgSend(v3, "length");
  if ( v4 )
  {
    v5 = v4;
    v6 = malloc(4 * v4);
    if ( !v6 )
    {
LABEL_23:
      objc_release(v3);
      goto LABEL_24;
    }
    v7 = v6;
    v8 = 0;
    v9 = 0;
    do
    {
      v10 = (unsigned int)objc_msgSend(v3, "characterAtIndex:", v8);
      if ( (v10 & 0xFC00) == 0xD800 )
      {
        if ( ++v8 >= v5 || (v11 = (unsigned int)objc_msgSend(v3, "characterAtIndex:", v8), (v11 & 0xFC00) != 0xDC00) )
        {
LABEL_22:
          free(v7);
          goto LABEL_23;
        }
        v10 = v11 + (v10 << 10) - 56613888;
      }
      else if ( (v10 & 0xFC00) == 0xDC00 )
      {
        goto LABEL_22;
      }
      *((_DWORD *)v7 + v9++) = v10;
      ++v8;
    }
    while ( v8 < v5 );
    objc_release(v3);
    if ( v9 <= 0x400 )
    {
      if ( v9 )
      {
        v12 = 0;
        for ( i = 0; i != v9; ++i )
        {
          v14 = *((_DWORD *)v7 + i);
          if ( v14 > 0x7F )
          {
            if ( (sub_1002377D4() & 1) == 0 )
              goto LABEL_21;
          }
          else
          {
            if ( v12 >= 1024 )
              goto LABEL_21;
            v50[v12++] = v14;
          }
        }
        v15 = v9;
      }
      else
      {
        v15 = 0;
        v12 = 0;
      }
      if ( v12 != v15 )
      {
        v18 = v12;
        if ( v12 )
        {
          v18 = v12;
          if ( v12 <= 1023 )
          {
            v18 = v12 + 1;
            v50[v12] = 45;
          }
        }
        if ( v12 >= v15 )
          goto LABEL_82;
        v19 = 0;
        v20 = 128;
        v21 = 72;
        v22 = 1;
        while ( 2 )
        {
          v23 = 0;
          v24 = -1;
          do
          {
            v25 = *((_DWORD *)v7 + v23);
            if ( v25 >= v24 )
              v26 = v24;
            else
              v26 = *((_DWORD *)v7 + v23);
            if ( v25 >= v20 )
              v24 = v26;
            ++v23;
          }
          while ( v9 != v23 );
          if ( v24 != -1 )
          {
            v27 = v24 - v20;
            if ( ~v19 / (v12 + 1) >= v27 )
            {
              v28 = 0;
              v29 = v19 + (v12 + 1) * v27;
              do
              {
                v30 = *((_DWORD *)v7 + v28);
                if ( v30 >= v24 )
                {
                  if ( v30 == v24 )
                  {
                    v31 = 36 - v21;
                    if ( v21 + 26 <= 0x24 )
                      v31 = 26;
                    if ( v21 >= 0x24 )
                      v32 = 1;
                    else
                      v32 = v31;
                    if ( v29 >= v32 )
                    {
                      if ( v18 <= 1024 )
                        v35 = 1024;
                      else
                        v35 = v18;
                      v36 = 72;
                      v33 = v29;
                      while ( v35 != v18 )
                      {
                        v37 = v33 - v32;
                        v38 = (unsigned int)(36 - v32);
                        v33 = (v33 - v32) / v38;
                        v39 = v32 + v37 - v33 * v38;
                        if ( v39 >= 0x1A )
                          v40 = 22;
                        else
                          v40 = 97;
                        v41 = v40 + v39;
                        v34 = v18 + 1;
                        v50[v18] = v41;
                        v42 = v36 - v21;
                        if ( v36 >= v21 + 26 )
                          v42 = 26;
                        if ( v36 <= v21 )
                          v32 = 1;
                        else
                          v32 = v42;
                        v36 += 36;
                        v18 = v34;
                        if ( v33 < v32 )
                          goto LABEL_68;
                      }
                      goto LABEL_21;
                    }
                    LODWORD(v33) = v29;
                    v34 = v18;
LABEL_68:
                    if ( v34 >= 1024 )
                      goto LABEL_21;
                    if ( (unsigned int)v33 >= 0x1A )
                      v43 = 22;
                    else
                      v43 = 97;
                    v50[v34] = v43 + v33;
                    ++v12;
                    v44 = v29 >> 1;
                    if ( (v22 & 1) != 0 )
                      v44 = v29 / 0x2BC;
                    v45 = v44 / v12 + v44;
                    if ( v45 < 0x1C8 )
                    {
                      v46 = 0;
                    }
                    else
                    {
                      v46 = 0;
                      v47 = v44 / v12 + v44;
                      do
                      {
                        v45 = v47 / 0x23;
                        v46 += 36;
                        v48 = v47 >> 3;
                        v47 /= 0x23u;
                      }
                      while ( v48 > 0x7CA );
                    }
                    v29 = 0;
                    v22 = 0;
                    v18 = v34 + 1;
                    v21 = v46 + 4 * ((9 * (_WORD)v45) & 0x3FFFu) / (unsigned __int16)(v45 + 38);
                  }
                }
                else
                {
                  if ( v29 == -1 )
                    goto LABEL_21;
                  ++v29;
                }
                ++v28;
              }
              while ( v28 != v15 );
              v19 = v29 + 1;
              v20 = v24 + 1;
              if ( v12 < v15 )
                continue;
LABEL_82:
              if ( v18 < 1024 )
              {
                v50[v18] = 0;
                free(v7);
                v49 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v50));
                v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("xn--"), "stringByAppendingString:", v49));
                objc_release(v49);
                goto LABEL_25;
              }
            }
          }
          break;
        }
      }
    }
  }
  else
  {
    objc_release(v3);
    v7 = 0;
  }
LABEL_21:
  free(v7);
LABEL_24:
  v16 = objc_retain(v3);
LABEL_25:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v16);
}

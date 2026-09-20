// -[DLWMieruTrafficPattern parseTCPFragmentData:] @ 0x1000c4b48
bool __cdecl -[DLWMieruTrafficPattern parseTCPFragmentData:](DLWMieruTrafficPattern *self, SEL a2, id a3)
{
  id v4; // x19
  _BYTE *v5; // x21
  unsigned __int64 v6; // x26
  void *v7; // x0
  unsigned __int64 v8; // x9
  unsigned __int64 v9; // x8
  char *v10; // x25
  unsigned __int64 v11; // x24
  unsigned __int64 v12; // x27
  bool v13; // w22
  bool v14; // cc
  unsigned __int64 v15; // x26
  void *v16; // x0
  unsigned __int64 v17; // x9
  __int64 v18; // x8
  char v19; // t1
  unsigned __int64 v21; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  if ( objc_msgSend(v4, "length") )
  {
    v6 = 0;
    while ( 1 )
    {
      v7 = objc_msgSend(v4, "length");
      if ( v6 >= (unsigned __int64)v7 )
        break;
      v8 = 0;
      v9 = 0;
      v10 = &v5[v6 + 1];
      v11 = v6 + 2;
      while ( 1 )
      {
        v12 = v6 + 1;
        v9 |= (unsigned __int64)(v5[v6] & 0x7F) << v8;
        if ( (v5[v6] & 0x80) == 0 )
          break;
        v13 = 0;
        if ( v12 < (unsigned __int64)v7 )
        {
          ++v10;
          ++v11;
          ++v6;
          v14 = v8 > 0x38;
          v8 += 7LL;
          if ( !v14 )
            continue;
        }
        goto LABEL_28;
      }
      v21 = v6 + 1;
      if ( (v9 & 7) != 0 || (v15 = v9 >> 3, (unsigned int)(v9 >> 3) - 1 > 1) )
      {
        if ( !(unsigned int)sub_1000C4A24(v5, objc_msgSend(v4, "length"), &v21, v9 & 7) )
          break;
        v11 = v21;
      }
      else
      {
        v16 = objc_msgSend(v4, "length");
        if ( v12 >= (unsigned __int64)v16 )
          break;
        v17 = 0;
        v18 = 0;
        while ( 1 )
        {
          v19 = *v10++;
          v18 |= (unsigned __int64)(v19 & 0x7F) << v17;
          if ( (v19 & 0x80) == 0 )
            break;
          v13 = 0;
          if ( v11 < (unsigned __int64)v16 )
          {
            ++v11;
            v14 = v17 > 0x38;
            v17 += 7LL;
            if ( !v14 )
              continue;
          }
          goto LABEL_28;
        }
        v21 = v11;
        if ( (_DWORD)v15 == 1 )
        {
          -[DLWMieruTrafficPattern setTcpFragmentEnabled:](self, "setTcpFragmentEnabled:", v18 != 0);
          -[DLWMieruTrafficPattern setTcpFragmentEnableSet:](self, "setTcpFragmentEnableSet:", 1);
        }
        else
        {
          if ( (unsigned int)v18 > 0x64 )
            break;
          -[DLWMieruTrafficPattern setTcpFragmentMaxSleepMS:](self, "setTcpFragmentMaxSleepMS:", v18 & 0x7F);
          -[DLWMieruTrafficPattern setTcpFragmentMaxSleepMSSet:](self, "setTcpFragmentMaxSleepMSSet:", 1);
        }
      }
      v6 = v11;
      if ( v11 >= (unsigned __int64)objc_msgSend(v4, "length") )
        goto LABEL_27;
    }
    v13 = 0;
  }
  else
  {
LABEL_27:
    v13 = 1;
  }
LABEL_28:
  objc_release(v4);
  return v13;
}

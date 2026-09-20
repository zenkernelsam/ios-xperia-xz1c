// -[DLWScriptStream rejectDataWithName:] @ 0x1000bd2f4
id __cdecl -[DLWScriptStream rejectDataWithName:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  unsigned __int8 *v6; // x21
  __int64 v7; // x0
  int v8; // w8
  int v11; // w8
  id v13; // x0
  int v14; // w8

  v4 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("REJECT-DROP")) & 1) == 0 )
  {
    if ( ((unsigned int)-[DLWScriptStream isPlainHTTPProxyRequest](self, "isPlainHTTPProxyRequest") & 1) == 0 )
      goto LABEL_56;
    v6 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "UTF8String");
    v7 = (__int64)objc_msgSend(v4, "length");
    if ( v7 > 11 )
    {
      if ( v7 == 12 )
      {
        v14 = v6[11];
        if ( v14 == 89 )
        {
          if ( *(_QWORD *)v6 == 0x412D5443454A4552LL && *(_QWORD *)(v6 + 3) == 0x415252412D544345LL )
          {
            v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectArrayData](self, "rejectArrayData"));
            goto LABEL_57;
          }
          goto LABEL_56;
        }
        if ( v14 != 79 )
          goto LABEL_56;
        if ( *(_QWORD *)v6 != 0x562D5443454A4552LL || *(_QWORD *)(v6 + 3) != 0x454449562D544345LL )
          goto LABEL_56;
        v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectVideoData](self, "rejectVideoData"));
        goto LABEL_57;
      }
      if ( v7 != 14 || v6[13] != 70 )
        goto LABEL_56;
      if ( *(_QWORD *)v6 != 0x542D5443454A4552LL || *(_QWORD *)(v6 + 5) != 0x4947594E49542D54LL )
        goto LABEL_56;
    }
    else
    {
      if ( v7 != 10 )
      {
        if ( v7 != 11 )
          goto LABEL_56;
        v8 = v6[10];
        if ( v8 != 84 )
        {
          if ( v8 == 80 && *(_QWORD *)v6 == 0x442D5443454A4552LL && *((_WORD *)v6 + 4) == 20306 )
            goto LABEL_2;
          goto LABEL_56;
        }
        if ( *(_QWORD *)v6 != 0x442D5443454A4552LL || *((_WORD *)v6 + 4) != 17225 )
        {
LABEL_56:
          v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectNoneData](self, "rejectNoneData"));
          goto LABEL_57;
        }
        v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectDictData](self, "rejectDictData"));
LABEL_57:
        v5 = v13;
        goto LABEL_58;
      }
      v11 = v6[9];
      if ( v11 != 71 )
      {
        if ( v11 != 48 )
          goto LABEL_56;
        if ( *(_QWORD *)v6 != 0x322D5443454A4552LL || v6[8] != 48 )
          goto LABEL_56;
        v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream reject200Data](self, "reject200Data"));
        goto LABEL_57;
      }
      if ( *(_QWORD *)v6 != 0x492D5443454A4552LL || v6[8] != 77 )
        goto LABEL_56;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectGIFData](self, "rejectGIFData"));
    goto LABEL_57;
  }
LABEL_2:
  v5 = 0;
LABEL_58:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}

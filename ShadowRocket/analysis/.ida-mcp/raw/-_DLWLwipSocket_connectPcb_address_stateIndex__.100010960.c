// -[DLWLwipSocket connectPcb:address:stateIndex:] @ 0x100010960 size=0x148
id __cdecl -[DLWLwipSocket connectPcb:address:stateIndex:](DLWLwipSocket *self, SEL a2, tcp_pcb *a3, id a4, int a5)
{
  id v7; // x0
  void *v8; // x19
  void *v9; // x22
  int v10; // w8
  char *v11; // x0
  __int64 v12; // x2
  __int64 v13; // x0
  __int64 v14; // x22
  id v15; // x0
  __int128 v17; // [xsp+0h] [xbp-40h] BYREF
  __int64 v18; // [xsp+10h] [xbp-30h]

  v7 = objc_retain(a4);
  v8 = v7;
  v9 = 0;
  if ( a3 && v7 )
  {
    if ( (self->flags & 2) != 0 )
    {
      -[DLWLwipSocket closePcb:](self, "closePcb:", a3);
    }
    else
    {
      v10 = *((unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v7), "bytes", 0, 0, 0) + 1);
      if ( v10 == 30 )
      {
        v11 = (char *)objc_msgSend(objc_retainAutorelease(v8), "bytes");
        BYTE4(v18) = 6;
        v17 = *(_OWORD *)(v11 + 8);
      }
      else
      {
        if ( v10 != 2 )
        {
          v15 = objc_retainAutoreleasedReturnValue(
                  -[DLWLwipSocket errorWithCode:message:](
                    self,
                    "errorWithCode:message:",
                    2,
                    CFSTR("invalid sockaddr family")));
          goto LABEL_13;
        }
        v11 = (char *)objc_msgSend(objc_retainAutorelease(v8), "bytes");
        BYTE4(v18) = 0;
        LODWORD(v17) = *((_DWORD *)v11 + 1);
      }
      v12 = bswap32(*((unsigned __int16 *)v11 + 1)) >> 16;
      a3->var13 |= 0x40u;
      v13 = tcp_connect(a3, &v17, v12, sub_100010AA8);
      if ( (_DWORD)v13 )
      {
        v14 = v13;
        -[DLWLwipSocket closePcb:](self, "closePcb:", a3, (_QWORD)v17);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](self, "lwipErrorWithErrno:", v14));
LABEL_13:
        v9 = v15;
        goto LABEL_14;
      }
    }
    v9 = 0;
  }
LABEL_14:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
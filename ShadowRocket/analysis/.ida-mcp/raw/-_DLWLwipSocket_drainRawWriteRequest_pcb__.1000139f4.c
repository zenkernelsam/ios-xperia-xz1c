// -[DLWLwipSocket drainRawWriteRequest:pcb:] @ 0x1000139f4
bool __cdecl -[DLWLwipSocket drainRawWriteRequest:pcb:](DLWLwipSocket *self, SEL a2, id a3, tcp_pcb *a4)
{
  id v6; // x19
  void *v7; // x22
  void *v8; // x23
  void *v9; // x24
  unsigned __int64 v10; // x26
  char v11; // w24
  void *v12; // x22
  _BYTE *v13; // x23
  unsigned __int64 v14; // x27
  void *v15; // x23
  void *v16; // x22
  char *v17; // x0
  bool v18; // cc
  __int64 v19; // x3
  __int64 v20; // x22
  void *v21; // x22
  void *v22; // x23
  void *v23; // x24
  __int64 v24; // x0
  __int64 v25; // x2
  DLWLwipSocket *v26; // x0
  void *v27; // x21
  void *v28; // x22
  void *v29; // x23
  bool v30; // w20
  id v31; // x21

  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "bytesWritten");
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "data"));
  v9 = objc_msgSend(v8, "length");
  objc_release(v8);
  if ( v7 < v9 )
  {
    LODWORD(v10) = a4->var41;
    if ( a4->var41 )
    {
      v11 = 0;
      while ( 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "data"));
        v13 = objc_msgSend(v12, "length");
        v14 = v13 - (_BYTE *)objc_msgSend(v6, "bytesWritten");
        objc_release(v12);
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "data"));
        v16 = objc_msgSend(objc_retainAutorelease(v15), "bytes");
        v17 = (char *)objc_msgSend(v6, "bytesWritten");
        v18 = v14 > (unsigned int)v10;
        v10 = v14 >= (unsigned int)v10 ? (unsigned int)v10 : v14;
        v19 = v18 ? 3LL : 1LL;
        v20 = tcp_write(a4, &v17[(_QWORD)v16], (unsigned __int16)v10, v19);
        objc_release(v15);
        if ( (_DWORD)v20 )
          break;
        objc_msgSend(v6, "setBytesWritten:", (char *)objc_msgSend(v6, "bytesWritten") + v10);
        v21 = objc_msgSend(v6, "bytesWritten");
        v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "data"));
        v23 = objc_msgSend(v22, "length");
        objc_release(v22);
        if ( v21 < v23 )
        {
          LODWORD(v10) = a4->var41;
          v11 = 1;
          if ( a4->var41 )
            continue;
        }
        goto LABEL_16;
      }
      if ( (unsigned __int8)v20 != 255 )
      {
        v26 = self;
        v25 = v20;
        goto LABEL_21;
      }
      if ( (v11 & 1) == 0 )
        goto LABEL_18;
LABEL_16:
      v24 = tcp_output(a4);
      if ( !(_DWORD)v24 )
        goto LABEL_18;
      v25 = v24;
      v26 = self;
LABEL_21:
      v31 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](v26, "lwipErrorWithErrno:", v25));
      -[DLWLwipSocket closeWithError:](self, "closeWithError:", v31);
      objc_release(v31);
      goto LABEL_22;
    }
  }
LABEL_18:
  v27 = objc_msgSend(v6, "bytesWritten");
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "data"));
  v29 = objc_msgSend(v28, "length");
  objc_release(v28);
  if ( v27 != v29 )
  {
LABEL_22:
    v30 = 0;
    goto LABEL_23;
  }
  -[DLWLwipSocket completeFirstWriteRequest](self, "completeFirstWriteRequest");
  v30 = 1;
LABEL_23:
  objc_release(v6);
  return v30;
}

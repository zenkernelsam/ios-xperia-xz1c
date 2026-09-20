// -[DLWLwipSocket drainOpenSSLWriteRequest:] @ 0x100013874
bool __cdecl -[DLWLwipSocket drainOpenSSLWriteRequest:](DLWLwipSocket *self, SEL a2, id a3)
{
  id v4; // x0
  void *i; // x19
  void *v6; // x21
  void *v7; // x22
  void *v8; // x23
  OpenSSLContext *opensslContext; // x21
  void *v10; // x22
  void *v11; // x23
  void *v12; // x24
  void *v13; // x25
  __int64 v14; // x21
  char *v15; // x0
  bool v16; // w20
  id v17; // x21
  __int64 v19; // [xsp+8h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  for ( i = v4; ; v4 = i )
  {
    v6 = objc_msgSend(v4, "bytesWritten");
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(i, "data"));
    v8 = objc_msgSend(v7, "length");
    objc_release(v7);
    if ( v6 >= v8 )
    {
      -[DLWLwipSocket completeFirstWriteRequest](self, "completeFirstWriteRequest");
      v16 = 1;
      goto LABEL_11;
    }
    v19 = 0;
    opensslContext = self->opensslContext;
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(i, "data"));
    v11 = objc_msgSend(objc_retainAutorelease(v10), "bytes");
    v12 = objc_msgSend(i, "bytesWritten");
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(i, "data"));
    v14 = OpenSSLWrite(
            opensslContext,
            (__int64)v12 + (_QWORD)v11,
            (_BYTE *)objc_msgSend(v13, "length") - (_BYTE *)objc_msgSend(i, "bytesWritten"),
            &v19);
    objc_release(v13);
    objc_release(v10);
    if ( v19 )
    {
      v15 = (char *)objc_msgSend(i, "bytesWritten");
      objc_msgSend(i, "setBytesWritten:", &v15[v19]);
    }
    if ( (_DWORD)v14 )
      break;
  }
  if ( (_DWORD)v14 != -9803 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", v14));
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", v17);
    objc_release(v17);
  }
  v16 = 0;
LABEL_11:
  objc_release(i);
  return v16;
}

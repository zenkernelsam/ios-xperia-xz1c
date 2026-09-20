// -[DLWDohSocket supportsRetryForQueryId:otherId:] @ 0x1001a5748 size=0x26c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDohSocket supportsRetryForQueryId:otherId:](
        DLWDohSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  __int64 v4; // x22
  __int64 v5; // x23
  DLWDohSocket *v6; // x19
  __int64 v7; // x21
  __int64 v8; // x20
  NSMutableIndexSet *v9; // x24
  NSMutableIndexSet *v10; // x26
  unsigned int v11; // w25
  _BOOL4 v12; // w27
  NSMutableIndexSet *v13; // x24
  NSMutableIndexSet *v14; // x25
  unsigned __int8 v15; // w26
  DLWDoqSocket *v16; // x20
  int flags; // w8
  DLWChainSocket *v18; // x21
  NSMutableIndexSet *v19; // x22
  unsigned int v20; // w21
  NSMutableIndexSet *v21; // x21
  unsigned __int8 v22; // w20

  v4 = a4;
  v5 = a3;
  v6 = self;
  v7 = __rev16(a3);
  v8 = __rev16(a4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
  if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v9, "containsIndex:", v7) )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](v6, "h3QuerySet"));
    v11 = (unsigned int)-[NSMutableIndexSet containsIndex:](v10, "containsIndex:", v7);
    objc_release(v10);
    objc_release(v9);
    v12 = v5 == v4;
    if ( (_DWORD)v5 == (_DWORD)v4 || !v11 )
    {
      if ( !v11 )
        goto LABEL_16;
      goto LABEL_13;
    }
    goto LABEL_9;
  }
  objc_release(v9);
  if ( (_DWORD)v5 != (_DWORD)v4 )
  {
    v12 = 0;
LABEL_9:
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](v6, "querySet"));
    if ( ((unsigned int)-[NSMutableIndexSet containsIndex:](v13, "containsIndex:", v8) & 1) != 0 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](v6, "h3QuerySet"));
      v15 = (unsigned __int8)-[NSMutableIndexSet containsIndex:](v14, "containsIndex:", v8);
      objc_release(v14);
      objc_release(v13);
      if ( (v15 & 1) == 0 )
        goto LABEL_16;
    }
    else
    {
      objc_release(v13);
    }
    goto LABEL_13;
  }
  v12 = 1;
LABEL_13:
  if ( -[DLWDohSocket shouldUseHTTP3](v6, "shouldUseHTTP3") )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](v6, "quic"));
    LOBYTE(v6) = -[DLWDoqSocket supportsRetryForQueryId:otherId:](v16, "supportsRetryForQueryId:otherId:", v5, v4);
    goto LABEL_15;
  }
LABEL_16:
  if ( (v6->flags & 5) == 0 )
    goto LABEL_29;
  if ( -[DLWDNSBaseSocket pending](v6, "pending") )
    goto LABEL_29;
  if ( -[DLWDobSocket resolving](v6, "resolving") )
    goto LABEL_29;
  flags = v6->flags;
  if ( (flags & 0x800) != 0 )
    goto LABEL_29;
  if ( (flags & 0x100) != 0 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](v6, "h3QuerySet"));
    v20 = (unsigned int)-[NSMutableIndexSet containsIndex:](v19, "containsIndex:", v7);
    objc_release(v19);
    if ( ((v12 | v20) & 1) != 0 )
    {
      if ( (v20 & 1) == 0 )
        goto LABEL_21;
    }
    else
    {
      v21 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](v6, "h3QuerySet"));
      v22 = (unsigned __int8)-[NSMutableIndexSet containsIndex:](v21, "containsIndex:", v8);
      objc_release(v21);
      if ( (v22 & 1) == 0 )
        goto LABEL_21;
    }
LABEL_29:
    LOBYTE(v6) = 0;
    return (char)v6;
  }
LABEL_21:
  if ( (v6->flags & 0x200) != 0 )
  {
    LOBYTE(v6) = 1;
    return (char)v6;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](v6, "socket"));
  if ( v16 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](v6, "socket"));
    LODWORD(v6) = !-[DLWChainSocket isConnected](v18, "isConnected");
    objc_release(v18);
  }
  else
  {
    LOBYTE(v6) = 1;
  }
LABEL_15:
  objc_release(v16);
  return (char)v6;
}
// -[DLWDNSQuery transferBlock:queue:] @ 0x1000a45bc
void __cdecl -[DLWDNSQuery transferBlock:queue:](DLWDNSQuery *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x23
  __int64 v8; // x1
  void *v9; // x20
  void *v10; // x21
  NSMutableArray *v11; // x21
  NSMutableArray *v12; // x21
  NSMutableArray *v13; // x19

  if ( a3 )
  {
    v6 = objc_retain(a4);
    v7 = objc_retain(a3);
    v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSQueryCallback, v8);
    v10 = objc_msgSend(v7, "copy");
    objc_release(v7);
    objc_msgSend(v9, "setBlock:", v10);
    objc_release(v10);
    objc_msgSend(v9, "setQueue:", v6);
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
    objc_release(v11);
    if ( !v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 2));
      -[DLWDNSQuery setCallbacks:](self, "setCallbacks:", v12);
      objc_release(v12);
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
    -[NSMutableArray addObject:](v13, "addObject:", v9);
    objc_release(v13);
    objc_release(v9);
  }
}

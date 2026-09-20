// -[DLWDNSQuery transferQuery:] @ 0x1000a44d8
void __cdecl -[DLWDNSQuery transferQuery:](DLWDNSQuery *self, SEL a2, id a3)
{
  DLWDNSQuery *v4; // x0
  DLWDNSQuery *v5; // x19
  NSMutableArray *v6; // x21
  NSMutableArray *v7; // x21
  NSMutableArray *v8; // x21
  NSMutableArray *v9; // x22

  v4 = (DLWDNSQuery *)objc_retain(a3);
  v5 = v4;
  if ( self != v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](v4, "callbacks"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
      objc_release(v7);
      if ( v7 )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](v5, "callbacks"));
        -[NSMutableArray addObjectsFromArray:](v8, "addObjectsFromArray:", v9);
      }
      else
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](v5, "callbacks"));
        v9 = (NSMutableArray *)-[NSMutableArray mutableCopy](v8, "mutableCopy");
        -[DLWDNSQuery setCallbacks:](self, "setCallbacks:", v9);
      }
      objc_release(v9);
      objc_release(v8);
    }
  }
  objc_release(v5);
}

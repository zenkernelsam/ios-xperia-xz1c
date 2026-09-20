// -[DLWGroupManager reload] @ 0x10010bc88
void __cdecl -[DLWGroupManager reload](DLWGroupManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  NSString *v4; // x0
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x22
  NSString *v8; // x23
  unsigned __int8 v9; // w24

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  -[DLWGroupManager unarchive](self, "unarchive");
  if ( !-[DLWGroupManager timeout](self, "timeout") )
    -[DLWGroupManager setTimeout:](self, "setTimeout:", 3);
  if ( !-[DLWGroupManager interval](self, "interval") )
    -[DLWGroupManager setInterval:](self, "setInterval:", 600);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  if ( !v4 )
    goto LABEL_11;
  v5 = v4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  if ( !-[NSString length](v6, "length") )
  {
    objc_release(v6);
    objc_release(v5);
LABEL_11:
    -[DLWGroupManager setUrl:](self, "setUrl:", CFSTR("http://www.gstatic.com/generate_204"));
    return;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  if ( -[NSString hasPrefix:](v7, "hasPrefix:", CFSTR("http://")) )
  {
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    return;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  v9 = -[NSString hasPrefix:](v8, "hasPrefix:", CFSTR("https://"));
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  if ( (v9 & 1) == 0 )
    goto LABEL_11;
}

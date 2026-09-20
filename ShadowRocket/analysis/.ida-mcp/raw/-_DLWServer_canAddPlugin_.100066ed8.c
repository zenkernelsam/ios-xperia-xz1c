// -[DLWServer canAddPlugin] @ 0x100066ed8
bool __cdecl -[DLWServer canAddPlugin](DLWServer *self, SEL a2)
{
  int v2; // w8
  char v3; // w25
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x22
  int v8; // w8
  NSString *v10; // x23
  NSString *v11; // x24

  v2 = (*(_DWORD *)&self->support >> 20) & 3;
  if ( !v2 )
  {
    if ( !-[DLWServer mux](self, "mux") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( !-[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("HTTP2")) )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
        if ( !-[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("h2")) )
        {
          v7 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
          if ( !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("xhttp")) )
          {
            v10 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
            if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("grpc")) )
            {
              v3 = 0;
            }
            else
            {
              v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
              v3 = !-[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("mkcp"));
              objc_release(v11);
            }
            objc_release(v10);
            objc_release(v7);
            objc_release(v6);
            objc_release(v5);
            if ( (v3 & 1) != 0 )
              v8 = 0x200000;
            else
              v8 = 0x100000;
            goto LABEL_11;
          }
          objc_release(v7);
        }
        objc_release(v6);
      }
      objc_release(v5);
    }
    v3 = 0;
    v8 = 0x100000;
LABEL_11:
    *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFCFFFFF | v8;
    return v3 & 1;
  }
  v3 = v2 == 2;
  return v3 & 1;
}

// -[DLWServer supportsDatagram] @ 0x100066168
bool __cdecl -[DLWServer supportsDatagram](DLWServer *self, SEL a2)
{
  int v2; // w8
  bool result; // w0
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x22
  NSString *v8; // x23
  int v9; // w8
  NSString *v10; // x24
  unsigned __int8 v11; // w25

  v2 = (*(_DWORD *)&self->support >> 28) & 3;
  if ( v2 )
    return v2 == 2;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString hasPrefix:](v5, "hasPrefix:", CFSTR("Hysteria")) )
    goto LABEL_10;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("TUIC")) )
  {
LABEL_9:
    objc_release(v6);
LABEL_10:
    objc_release(v5);
    goto LABEL_11;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("Mieru")) )
  {
LABEL_8:
    objc_release(v7);
    goto LABEL_9;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Juicity")) )
  {
    objc_release(v8);
    goto LABEL_8;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v11 = -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("WireGuard"));
  objc_release(v10);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  if ( (v11 & 1) == 0 )
  {
    result = 0;
    v9 = 0x10000000;
    goto LABEL_12;
  }
LABEL_11:
  v9 = 0x20000000;
  result = 1;
LABEL_12:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xCFFFFFFF | v9;
  return result;
}

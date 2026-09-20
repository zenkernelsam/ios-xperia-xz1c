// -[DLWServer isSingleMux] @ 0x1000662e8
bool __cdecl -[DLWServer isSingleMux](DLWServer *self, SEL a2)
{
  bool result; // w0
  NSString *v4; // x20
  NSString *v5; // x21
  NSString *v6; // x22
  NSString *v7; // x23
  NSString *v8; // x24
  NSString *v9; // x25
  NSString *v10; // x26
  NSString *v11; // x27
  int v12; // w8
  NSString *v13; // x28
  unsigned __int8 v14; // [xsp+Ch] [xbp-64h]

  if ( (*((_WORD *)&self->support + 1) & 3) != 0 )
    return (*((_WORD *)&self->support + 1) & 3) == 2;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("kcptun")) )
    goto LABEL_18;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("mkcp")) )
  {
LABEL_17:
    objc_release(v5);
LABEL_18:
    objc_release(v4);
    goto LABEL_19;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("xhttp")) )
  {
LABEL_16:
    objc_release(v6);
    goto LABEL_17;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString hasPrefix:](v7, "hasPrefix:", CFSTR("Hysteria")) )
  {
LABEL_15:
    objc_release(v7);
    goto LABEL_16;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("HTTP2")) )
  {
LABEL_14:
    objc_release(v8);
    goto LABEL_15;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("TUIC")) )
  {
LABEL_13:
    objc_release(v9);
    goto LABEL_14;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("SSH")) )
  {
LABEL_12:
    objc_release(v10);
    goto LABEL_13;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("Juicity")) )
  {
    objc_release(v11);
    goto LABEL_12;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("v2ray-plugin"));
  objc_release(v13);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  if ( (v14 & 1) == 0 )
  {
    result = 0;
    v12 = 0x10000;
    goto LABEL_20;
  }
LABEL_19:
  v12 = 0x20000;
  result = 1;
LABEL_20:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFCFFFF | v12;
  return result;
}

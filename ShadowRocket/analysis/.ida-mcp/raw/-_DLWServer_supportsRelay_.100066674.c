// -[DLWServer supportsRelay] @ 0x100066674
bool __cdecl -[DLWServer supportsRelay](DLWServer *self, SEL a2)
{
  int v2; // w8
  unsigned int v3; // w0
  NSString *v5; // x20
  NSString *v6; // x21
  int v7; // w8
  NSString *v8; // x22
  unsigned __int8 v9; // w23

  v2 = (*(_DWORD *)&self->support >> 2) & 3;
  if ( !v2 )
  {
    if ( -[DLWServer udp](self, "udp") && -[DLWServer supportsUdp](self, "supportsUdp") )
      goto LABEL_10;
    v3 = -[DLWServer uot](self, "uot");
    if ( v3 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("HTTP2")) )
      {
LABEL_9:
        objc_release(v5);
LABEL_10:
        v7 = 8;
        LOBYTE(v3) = 1;
LABEL_14:
        *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFFFF3 | v7;
        return v3;
      }
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("HTTP3")) )
      {
        objc_release(v6);
        goto LABEL_9;
      }
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      v9 = -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Sudoku"));
      objc_release(v8);
      objc_release(v6);
      objc_release(v5);
      if ( (v9 & 1) != 0 )
        goto LABEL_10;
      LOBYTE(v3) = 0;
    }
    v7 = 4;
    goto LABEL_14;
  }
  LOBYTE(v3) = v2 == 2;
  return v3;
}

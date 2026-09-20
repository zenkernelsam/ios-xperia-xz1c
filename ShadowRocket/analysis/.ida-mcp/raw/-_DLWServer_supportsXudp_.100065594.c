// -[DLWServer supportsXudp] @ 0x100065594
bool __cdecl -[DLWServer supportsXudp](DLWServer *self, SEL a2)
{
  bool result; // w0
  NSString *v4; // x20
  NSString *v5; // x21
  unsigned int v6; // w22
  char v7; // w8

  if ( (*((_BYTE *)&self->support + 4) & 3) != 0 )
    return (*((_BYTE *)&self->support + 4) & 3) == 2;
  if ( -[DLWServer udp](self, "udp") != 3 )
    goto LABEL_8;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( !-[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("VLESS")) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("Vmess"));
    objc_release(v5);
    objc_release(v4);
    if ( v6 )
      goto LABEL_7;
LABEL_8:
    result = 0;
    v7 = 1;
    goto LABEL_9;
  }
  objc_release(v4);
LABEL_7:
  v7 = 2;
  result = 1;
LABEL_9:
  *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0xFC | v7;
  return result;
}

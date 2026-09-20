// -[DLWServer supportsTrojan] @ 0x1000684ac
bool __cdecl -[DLWServer supportsTrojan](DLWServer *self, SEL a2)
{
  int v2; // w8
  unsigned __int8 v3; // w20
  int v5; // w22
  NSString *v6; // x21

  v2 = (*(_DWORD *)&self->support >> 12) & 3;
  if ( v2 )
  {
    v3 = v2 == 2;
  }
  else
  {
    v5 = 4096;
    if ( -[DLWServer mux](self, "mux") )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      v3 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("Trojan"));
      objc_release(v6);
      if ( (v3 & 1) != 0 )
        v5 = 0x2000;
      else
        v5 = 4096;
    }
    else
    {
      v3 = 0;
    }
    *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFCFFF | v5;
  }
  return v3 & 1;
}

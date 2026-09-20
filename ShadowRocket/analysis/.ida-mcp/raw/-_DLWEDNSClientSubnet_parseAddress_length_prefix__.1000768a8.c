// -[DLWEDNSClientSubnet parseAddress:length:prefix:] @ 0x1000768a8
void __cdecl -[DLWEDNSClientSubnet parseAddress:length:prefix:](
        DLWEDNSClientSubnet *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        unsigned __int8 a5)
{
  __int64 v7; // x3
  NSData *v8; // x21

  v7 = (unsigned int)(a5 + 7) >> 3;
  if ( a4 == 4 && (a5 & 7) != 0 )
    a3[v7 - 1] &= -1 << (8 - (a5 & 7));
  if ( a5 && (a5 & 7) != 0 )
    a3[v7 - 1] &= -1 << (8 - (a5 & 7));
  v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:"));
  if ( a4 == 4 )
    -[DLWEDNSClientSubnet setAddress:](self, "setAddress:", v8);
  else
    -[DLWEDNSClientSubnet setAddress6:](self, "setAddress6:", v8);
  objc_release(v8);
}

// -[NSMutableData dlw_consumePrefixLength:] @ 0x1001116b0
void __cdecl -[NSMutableData dlw_consumePrefixLength:](NSMutableData *self, SEL a2, unsigned __int64 a3)
{
  if ( a3 )
  {
    if ( -[NSMutableData length](self, "length") <= a3 )
      -[NSMutableData setLength:](self, "setLength:", 0);
    else
      -[NSMutableData replaceBytesInRange:withBytes:length:](self, "replaceBytesInRange:withBytes:length:", 0, a3, 0, 0);
  }
}

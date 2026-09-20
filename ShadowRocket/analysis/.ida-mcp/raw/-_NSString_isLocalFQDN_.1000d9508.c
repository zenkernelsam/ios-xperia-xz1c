// -[NSString isLocalFQDN] @ 0x1000d9508
bool __cdecl -[NSString isLocalFQDN](NSString *self, SEL a2)
{
  if ( !-[NSString containsString:](self, "containsString:", CFSTR("."))
    || -[NSString hasSuffix:](self, "hasSuffix:", CFSTR(".local"))
    || -[NSString hasSuffix:](self, "hasSuffix:", CFSTR(".local.")) )
  {
    return 1;
  }
  else
  {
    return -[NSString hasSuffix:](self, "hasSuffix:", CFSTR(".localhost"));
  }
}

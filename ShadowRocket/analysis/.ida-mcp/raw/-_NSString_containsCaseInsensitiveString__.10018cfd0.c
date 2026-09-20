// -[NSString containsCaseInsensitiveString:] @ 0x10018cfd0
bool __cdecl -[NSString containsCaseInsensitiveString:](NSString *self, SEL a2, id a3)
{
  return -[NSString rangeOfString:options:](self, "rangeOfString:options:", a3, 1) != (void *)0x7FFFFFFFFFFFFFFFLL;
}

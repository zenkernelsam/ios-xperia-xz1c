// sub_1000461EC @ 0x1000461ec
NSString *sub_1000461EC()
{
  unsigned int v0; // w8

  v0 = bswap32(xmmword_100801428);
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("::ffff:0:%x:%x"),
           HIWORD(v0),
           (unsigned __int16)v0);
}

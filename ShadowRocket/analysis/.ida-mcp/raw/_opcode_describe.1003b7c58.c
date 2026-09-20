// _opcode_describe @ 0x1003b7c58
char *__fastcall opcode_describe(unsigned int a1)
{
  if ( a1 >= 0x2B )
    return (char *)&unk_10072F590;
  else
    return (char *)&unk_10072F030 + 32 * a1;
}

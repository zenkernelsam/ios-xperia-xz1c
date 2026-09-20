// -[DLWDohSocket shouldUseHTTP3] @ 0x1001a59b4 size=0x58
bool __cdecl -[DLWDohSocket shouldUseHTTP3](DLWDohSocket *self, SEL a2)
{
  DLWDoqSocket *v2; // x0
  bool v3; // w19

  if ( (self->flags & 0x1188) != 0x88 )
    return 0;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
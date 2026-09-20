// -[DLWMkcpConnection handleOption:] @ 0x10044dd48
void __cdecl -[DLWMkcpConnection handleOption:](DLWMkcpConnection *self, SEL a2, unsigned __int8 a3)
{
  unsigned int v4; // w0
  __int64 v5; // x2

  if ( (a3 & 1) != 0 )
  {
    v4 = -[DLWMkcpConnection state](self, "state");
    if ( v4 == 1 )
    {
      v5 = 3;
      goto LABEL_7;
    }
    if ( !v4 )
    {
      v5 = 2;
LABEL_7:
      -[DLWMkcpConnection setState:](self, "setState:", v5);
    }
  }
}

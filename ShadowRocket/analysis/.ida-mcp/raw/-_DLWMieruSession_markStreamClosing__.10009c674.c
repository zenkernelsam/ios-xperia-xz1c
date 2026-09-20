// -[DLWMieruSession markStreamClosing:] @ 0x10009c674 size=0x5c
void __cdecl -[DLWMieruSession markStreamClosing:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x20

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 && ((unsigned int)objc_msgSend(v4, "closing") & 1) == 0 )
  {
    objc_msgSend(v5, "setClosing:", 1);
    ++self->_closingStreamCount;
  }
  objc_release(v5);
}
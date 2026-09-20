// -[DLWMieruSession markStreamFinishedClosing:] @ 0x10009c6d0 size=0x74
void __cdecl -[DLWMieruSession markStreamFinishedClosing:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  unsigned __int64 closingStreamCount; // x9
  unsigned __int64 v7; // x9
  _BOOL8 v8; // x2

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 && (unsigned int)objc_msgSend(v4, "closing") )
  {
    objc_msgSend(v5, "setClosing:", 0);
    closingStreamCount = self->_closingStreamCount;
    if ( closingStreamCount )
    {
      v7 = closingStreamCount - 1;
      self->_closingStreamCount = v7;
      v8 = v7 != 0;
    }
    else
    {
      v8 = 0;
    }
    -[DLWMuxSession setWaitingForFIN:](self, "setWaitingForFIN:", v8);
  }
  objc_release(v5);
}
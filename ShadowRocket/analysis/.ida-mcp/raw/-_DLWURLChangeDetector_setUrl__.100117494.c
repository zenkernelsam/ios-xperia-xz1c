// -[DLWURLChangeDetector setUrl:] @ 0x100117494
void __cdecl -[DLWURLChangeDetector setUrl:](DLWURLChangeDetector *self, SEL a2, id a3)
{
  id v5; // x0
  void *v6; // x20

  v5 = objc_retain(a3);
  v6 = v5;
  if ( !self->_url || ((unsigned int)objc_msgSend(v5, "isEqualToString:") & 1) == 0 )
  {
    objc_storeStrong((id *)&self->_url, a3);
    self->_state = 15;
  }
  objc_release(v6);
}

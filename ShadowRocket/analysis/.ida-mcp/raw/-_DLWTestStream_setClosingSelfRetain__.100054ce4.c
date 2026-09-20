// -[DLWTestStream setClosingSelfRetain:] @ 0x100054ce4
void __cdecl -[DLWTestStream setClosingSelfRetain:](DLWTestStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_closingSelfRetain, a3);
}

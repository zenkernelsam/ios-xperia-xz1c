// -[DLWMatchContext setSelfRef:] @ 0x100032cd8
void __cdecl -[DLWMatchContext setSelfRef:](DLWMatchContext *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_selfRef, a3);
}

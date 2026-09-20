// -[DLWLwipContext setOutputDelegate:] @ 0x1001ab28c
void __cdecl -[DLWLwipContext setOutputDelegate:](DLWLwipContext *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_outputDelegate, a3);
}

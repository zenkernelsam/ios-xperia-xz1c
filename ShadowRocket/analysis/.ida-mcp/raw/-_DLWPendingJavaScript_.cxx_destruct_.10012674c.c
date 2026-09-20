// -[DLWPendingJavaScript .cxx_destruct] @ 0x10012674c
void __cdecl -[DLWPendingJavaScript .cxx_destruct](DLWPendingJavaScript *self, SEL a2)
{
  objc_storeStrong(&self->_completionHandler, 0);
  objc_storeStrong((id *)&self->_source, 0);
}

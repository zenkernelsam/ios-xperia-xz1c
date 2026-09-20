// -[DLWWebKitRuntime .cxx_destruct] @ 0x100128044
void __cdecl -[DLWWebKitRuntime .cxx_destruct](DLWWebKitRuntime *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pendingJavaScripts, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_webView, 0);
}

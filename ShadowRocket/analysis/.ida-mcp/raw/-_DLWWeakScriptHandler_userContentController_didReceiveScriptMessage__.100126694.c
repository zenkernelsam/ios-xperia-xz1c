// -[DLWWeakScriptHandler userContentController:didReceiveScriptMessage:] @ 0x100126694
void __cdecl -[DLWWeakScriptHandler userContentController:didReceiveScriptMessage:](
        DLWWeakScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x21
  id v7; // x19
  id WeakRetained; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained((id *)&self->_target);
  objc_msgSend(WeakRetained, "userContentController:didReceiveScriptMessage:", v7, v6);
  objc_release(v6);
  objc_release(v7);
  objc_release(WeakRetained);
}

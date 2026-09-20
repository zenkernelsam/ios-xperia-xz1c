// -[NSNull forwardInvocation:] @ 0x100075de0
void __cdecl -[NSNull forwardInvocation:](NSNull *self, SEL a2, id a3)
{
  id v3; // x19

  v3 = objc_retain(a3);
  objc_msgSend(v3, "setTarget:", 0);
  objc_msgSend(v3, "invoke");
  objc_release(v3);
}

// -[DLWRuleManager prepareForSuspensionWithCompletion:] @ 0x10008f89c
void __cdecl -[DLWRuleManager prepareForSuspensionWithCompletion:](DLWRuleManager *self, SEL a2, id a3)
{
  void (__fastcall **v3)(_QWORD); // x19

  v3 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  if ( v3 )
  {
    if ( pthread_main_np() )
      v3[2](v3);
    else
      dispatch_async((dispatch_queue_t)&_dispatch_main_q, v3);
  }
  objc_release(v3);
}

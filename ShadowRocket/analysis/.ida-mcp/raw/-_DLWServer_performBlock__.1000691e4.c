// -[DLWServer performBlock:] @ 0x1000691e4
void __cdecl -[DLWServer performBlock:](DLWServer *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x20

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v4[2](v4);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
}

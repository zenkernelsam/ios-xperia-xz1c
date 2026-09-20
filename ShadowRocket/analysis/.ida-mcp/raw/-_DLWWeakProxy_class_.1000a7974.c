// -[DLWWeakProxy class] @ 0x1000a7974
Class __cdecl -[DLWWeakProxy class](DLWWeakProxy *self, SEL a2)
{
  id WeakRetained; // x19
  id v3; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  v3 = objc_retainAutoreleasedReturnValue((id)objc_opt_class(WeakRetained));
  objc_release(WeakRetained);
  return (Class)objc_autoreleaseReturnValue(v3);
}

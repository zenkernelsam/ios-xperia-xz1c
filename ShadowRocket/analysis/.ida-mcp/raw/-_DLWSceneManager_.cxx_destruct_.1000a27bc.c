// -[DLWSceneManager .cxx_destruct] @ 0x1000a27bc
void __cdecl -[DLWSceneManager .cxx_destruct](DLWSceneManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_scenes, 0);
  objc_storeStrong(&self->_group, 0);
}

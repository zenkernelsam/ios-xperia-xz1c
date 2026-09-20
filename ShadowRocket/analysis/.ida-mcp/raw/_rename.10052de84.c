// _rename @ 0x10052de84
// attributes: thunk
void __cdecl rename(
        const std::__fs::filesystem::path *__from,
        const std::__fs::filesystem::path *__to,
        std::error_code *__ec)
{
  _rename(__from, __to, __ec);
}

"""Class-template member identities: generic body spelling and explicit instantiation."""

from match_recovery.body_attribution import _explicitly_instantiates
from match_recovery.source.body import _template_member_spelling

HEADER = """
template <class T>
int ClassList<T>::add(int id) {
    return id;
}
template <class T>
void ClassList<T>::remove(int id) { }
"""


def test_template_member_resolves_to_its_generic_definition():
    assert _template_member_spelling("?add@?$ClassList@VSessionStruct@@@@QAEHH@Z", HEADER) == "ClassList<T>::add"
    assert _template_member_spelling("?add@Plain@@QAEHH@Z", HEADER) == ""
    assert _template_member_spelling("?missing@?$ClassList@VSessionStruct@@@@QAEHH@Z", HEADER) == ""


def test_explicit_instantiation_must_name_the_symbols_argument():
    symbol = "?add@?$ClassList@VSessionStruct@@@@QAEHH@Z"
    assert _explicitly_instantiates("template class ClassList<SessionStruct>;\n", "ClassList", symbol)
    assert not _explicitly_instantiates("template class ClassList<StringStruct>;\n", "ClassList", symbol)
    assert not _explicitly_instantiates("// template class ClassList<SessionStruct>;\n", "ClassList", symbol)
    assert not _explicitly_instantiates("ClassList<SessionStruct> list;\n", "ClassList", symbol)

"""Readable function names for the site's map (tools/site_names.py)."""
import unittest

from tools.site_names import rename_unit, without_params


def fn(name, demangled=None):
    metadata = {'virtual_address': '0'}
    if demangled:
        metadata['demangled_name'] = demangled
    return {'name': name, 'metadata': metadata}


class WithoutParams(unittest.TestCase):
    def test_method(self):
        self.assertEqual(without_params('cBatter::Update(float)'), 'cBatter::Update')

    def test_const_method(self):
        self.assertEqual(without_params('cPlayer::IsOutfieldSlot(void) const'), 'cPlayer::IsOutfieldSlot')

    def test_function_pointer_parameter(self):
        self.assertEqual(without_params('Sort(int (*)(void *, void *))'), 'Sort')

    def test_call_operator(self):
        self.assertEqual(without_params('cLess::operator()(int, int)'), 'cLess::operator()')

    def test_no_params(self):
        self.assertEqual(without_params('cScript::Create'), 'cScript::Create')
        self.assertEqual(without_params('fn_80003100'), 'fn_80003100')


class RenameUnit(unittest.TestCase):
    def test_readable_name_and_symbol_fallback(self):
        unit = {'functions': [fn('Update__7cBatterFf', 'cBatter::Update(float)'),
                              fn('fn_80003100'), fn('__builtin_new')]}
        rename_unit(unit)
        self.assertEqual([f['name'] for f in unit['functions']],
                         ['cBatter::Update', 'fn_80003100', '__builtin_new'])

    def test_overloads_keep_their_parameters(self):
        unit = {'functions': [fn('SetHeading__7cPlayerf', 'cPlayer::SetHeading(float)'),
                              fn('SetHeading__7cPlayerRC6COORD3', 'cPlayer::SetHeading(COORD3 const &)'),
                              fn('__10cBallState', 'cBallState::cBallState(void)'),
                              fn('__10cBallStateP11cBallFlight', 'cBallState::cBallState(cBallFlight *)'),
                              fn('Reset__10cBallState', 'cBallState::Reset(void)')]}
        rename_unit(unit)
        self.assertEqual([f['name'] for f in unit['functions']],
                         ['cPlayer::SetHeading(float)', 'cPlayer::SetHeading(COORD3 const &)',
                          'cBallState::cBallState()', 'cBallState::cBallState(cBallFlight *)',
                          'cBallState::Reset'])


if __name__ == '__main__':
    unittest.main()

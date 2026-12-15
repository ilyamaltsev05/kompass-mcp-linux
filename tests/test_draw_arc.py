import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','center':{'x':65,'y':15},'radius':15,'start_angle_deg':270,'sweep_angle_deg':180,'line_style':'solid'}

@pytest.mark.parametrize('sweep',[180,-180])
def test_arc_direction(call,sweep):
    args={**ARGS,'sweep_angle_deg':sweep}
    geometry={k:v for k,v in args.items() if k not in ('document_id','line_style')}
    result={'document_id':'doc-1','objects':[{'object_id':'arc-1','type':'arc','geometry':geometry,'line_style':'solid'}]}
    reply,calls=call('draw_arc',args,result)
    assert reply['structuredContent']==result
    assert calls[-1]['arguments']['sweep_angle_deg']==sweep

@pytest.mark.parametrize('patch',[{'radius':0},{'radius':-1},{'sweep_angle_deg':0},{'sweep_angle_deg':360},{'sweep_angle_deg':-360},{'sweep_angle_deg':720}])
def test_invalid_arc(call,patch):
    reply,calls=call('draw_arc',{**ARGS,**patch})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

// Breakout-room admin helpers the upstream binding doesn't expose (IBOAdmin, IBOData, IBOMeeting).
//
// Exposed as plain functions over IMeetingBOController instead of bound classes, so Python never owns
// (and never frees) an SDK-owned pointer, and zchar_t* strings come back as Python str.
// Signatures follow the Linux SDK reference for meeting_breakout_rooms_interface_v2.h.

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include "zoom_sdk.h"
#include "meeting_service_components/meeting_breakout_rooms_interface_v2.h"

namespace nb = nanobind;
using namespace std;
using namespace ZOOMSDK;

static string s(const zchar_t* p) { return p ? string(p) : string(); }

static vector<string> ids(IList<const zchar_t*>* list) {
  vector<string> out;
  if (!list) return out;
  for (int i = 0; i < list->GetCount(); i++) out.push_back(s(list->GetItem(i)));
  return out;
}

void init_bo_admin_binding(nb::module_& m) {
  m.def("bo_has_admin", [](IMeetingBOController* c) { return c && c->GetBOAdminHelper() != nullptr; });
  m.def("bo_has_data", [](IMeetingBOController* c) { return c && c->GetBODataHelper() != nullptr; });

  // [(room_id, room_name)]
  m.def("bo_rooms", [](IMeetingBOController* c) {
    vector<tuple<string, string>> out;
    IBOData* d = c ? c->GetBODataHelper() : nullptr;
    if (!d) return out;
    for (auto& id : ids(d->GetBOMeetingIDList())) {
      IBOMeeting* bo = d->GetBOMeetingByID(id.c_str());
      out.emplace_back(id, bo ? s(bo->GetBOName()) : string());
    }
    return out;
  });

  // [(bo_user_id, name)] for people in the main session not assigned to any room
  m.def("bo_unassigned", [](IMeetingBOController* c) {
    vector<tuple<string, string>> out;
    IBOData* d = c ? c->GetBODataHelper() : nullptr;
    if (!d) return out;
    for (auto& uid : ids(d->GetUnassignedUserList())) out.emplace_back(uid, s(d->GetBOUserName(uid.c_str())));
    return out;
  });

  // [(bo_user_id, name, BO_CTRL_USER_STATUS as int)] for one room
  m.def("bo_room_users", [](IMeetingBOController* c, const string& bo_id) {
    vector<tuple<string, string, int>> out;
    IBOData* d = c ? c->GetBODataHelper() : nullptr;
    IBOMeeting* bo = d ? d->GetBOMeetingByID(bo_id.c_str()) : nullptr;
    if (!bo) return out;
    for (auto& uid : ids(bo->GetBOUserList()))
      out.emplace_back(uid, s(d->GetBOUserName(uid.c_str())), static_cast<int>(bo->GetBOUserStatus(uid.c_str())));
    return out;
  });

  // -1 = no admin rights (not host/co-host), 0 = SDK refused, 1 = accepted
  m.def("bo_assign", [](IMeetingBOController* c, const string& uid, const string& bo_id) {
    IBOAdmin* a = c ? c->GetBOAdminHelper() : nullptr;
    if (!a) return -1;
    return a->AssignNewUserToRunningBO(uid.c_str(), bo_id.c_str()) ? 1 : 0;
  });
  m.def("bo_switch", [](IMeetingBOController* c, const string& uid, const string& bo_id) {
    IBOAdmin* a = c ? c->GetBOAdminHelper() : nullptr;
    if (!a) return -1;
    return a->SwitchAssignedUserToRunningBO(uid.c_str(), bo_id.c_str()) ? 1 : 0;
  });
}

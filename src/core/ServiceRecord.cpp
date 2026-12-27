#include "ServiceRecord.h"

#include <utility>

namespace vms {

ServiceRecord::ServiceRecord(std::string id, std::string volunteerId,
                             std::string activityId, double hours,
                             std::string date, std::string note)
    : id_(std::move(id)),
      volunteerId_(std::move(volunteerId)),
      activityId_(std::move(activityId)),
      hours_(hours),
      date_(std::move(date)),
      note_(std::move(note)) {}

const std::string& ServiceRecord::id() const noexcept { return id_; }

const std::string& ServiceRecord::volunteerId() const noexcept {
    return volunteerId_;
}

const std::string& ServiceRecord::activityId() const noexcept {
    return activityId_;
}

double ServiceRecord::hours() const noexcept { return hours_; }

const std::string& ServiceRecord::date() const noexcept { return date_; }

const std::string& ServiceRecord::note() const noexcept { return note_; }

} // namespace vms

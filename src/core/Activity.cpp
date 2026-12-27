#include "Activity.h"

#include <utility>

namespace vms {

Activity::Activity(std::string id, std::string title, std::string category,
                   std::string date, std::string place, double hoursPerPerson,
                   int capacity)
    : id_(std::move(id)),
      title_(std::move(title)),
      category_(std::move(category)),
      date_(std::move(date)),
      place_(std::move(place)),
      hoursPerPerson_(hoursPerPerson),
      capacity_(capacity) {}

const std::string& Activity::id() const noexcept { return id_; }

const std::string& Activity::title() const noexcept { return title_; }

const std::string& Activity::category() const noexcept { return category_; }

const std::string& Activity::date() const noexcept { return date_; }

const std::string& Activity::place() const noexcept { return place_; }

double Activity::hoursPerPerson() const noexcept { return hoursPerPerson_; }

int Activity::capacity() const noexcept { return capacity_; }

} // namespace vms

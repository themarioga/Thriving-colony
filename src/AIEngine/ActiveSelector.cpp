#include "ActiveSelector.h"

ActiveSelector::ActiveSelector(std::vector<Behaviour*> newChildren, i32 _urgent) : Selector(newChildren) {
    priority = nullptr;
    urgent = _urgent;
}

ActiveSelector::~ActiveSelector() {

}

Enumeration::BehaviourState ActiveSelector::Update() {
    for (i32 i = 0; i < (i32)children.size(); i++) {
        if (i == urgent && priority != nullptr) {
            if (priority -> Update() == Enumeration::BehaviourState::Success) return Enumeration::BehaviourState::Success;
            priority = nullptr;
        }
        if (children[i] -> Update() == Enumeration::BehaviourState::Success) return Enumeration::BehaviourState::Success;
    }
    return Enumeration::BehaviourState::Failure;
}

void ActiveSelector::setPriority(Behaviour* newPriority) {
    priority = newPriority;
}

Behaviour* ActiveSelector::getPriority() {
    return priority;
}

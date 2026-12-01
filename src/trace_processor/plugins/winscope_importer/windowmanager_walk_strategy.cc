/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "src/trace_processor/plugins/winscope_importer/windowmanager_walk_strategy.h"

#include <cstdint>
#include <functional>

#include "perfetto/base/logging.h"
#include "perfetto/ext/base/flat_hash_map.h"
#include "perfetto/protozero/field.h"

namespace perfetto::trace_processor::winscope {

WalkStrategy::~WalkStrategy() = default;

DfsWalkStrategy::DfsWalkStrategy() = default;

DfsWalkStrategy::~DfsWalkStrategy() = default;

void DfsWalkStrategy::Walk(
    const com::android::internal::pbzero::WindowManagerTraceEntry::Decoder&
        entry,
    const std::function<void(const com::android::internal::pbzero::
                                 RootWindowContainerProto::Decoder&)>& onRoot,
    const std::function<void(const com::android::internal::pbzero::
                                 WindowContainerChildProto::Decoder&,
                             int32_t parent_token,
                             uint32_t child_index)>& onChild) {
  com::android::internal::pbzero::WindowManagerServiceDumpProto::Decoder
      service(entry.window_manager_service());
  com::android::internal::pbzero::RootWindowContainerProto::Decoder root(
      service.root_window_container());

  onRoot(root);

  if (!root.has_window_container())
    return;

  com::android::internal::pbzero::WindowContainerProto::Decoder
      window_container(root.window_container());
  com::android::internal::pbzero::IdentifierProto::Decoder identifier(
      window_container.identifier());
  int32_t root_token = identifier.hash_code();

  ParseWindowContainerChildren(window_container, root_token, onChild);
}

void DfsWalkStrategy::ParseWindowContainerChildren(
    const com::android::internal::pbzero::WindowContainerProto::Decoder&
        window_container,
    int32_t parent_token,
    const std::function<void(const com::android::internal::pbzero::
                                 WindowContainerChildProto::Decoder&,
                             int32_t parent_token,
                             uint32_t child_index)>& onChild) {
  uint32_t index = 0;
  for (auto it = window_container.children(); it; ++it) {
    com::android::internal::pbzero::WindowContainerChildProto::Decoder child(
        *it);
    ParseWindowContainerChildProto(child, parent_token, index, onChild);
    ++index;
  }
}

void DfsWalkStrategy::ParseWindowContainerChildProto(
    const com::android::internal::pbzero::WindowContainerChildProto::Decoder&
        child,
    int32_t parent_token,
    uint32_t index,
    const std::function<void(const com::android::internal::pbzero::
                                 WindowContainerChildProto::Decoder&,
                             int32_t parent_token,
                             uint32_t child_index)>& onChild) {
  onChild(child, parent_token, index);

  if (child.has_window_container()) {
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(child.window_container());
    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        window_container.identifier());
    ParseWindowContainerChildren(window_container, identifier.hash_code(),
                                 onChild);
  } else if (child.has_display_content()) {
    com::android::internal::pbzero::DisplayContentProto::Decoder
        display_content(child.display_content());
    com::android::internal::pbzero::DisplayAreaProto::Decoder display_area(
        display_content.root_display_area());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(display_area.window_container());
    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        window_container.identifier());
    ParseWindowContainerChildren(window_container, identifier.hash_code(),
                                 onChild);
  } else if (child.has_display_area()) {
    com::android::internal::pbzero::DisplayAreaProto::Decoder display_area(
        child.display_area());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(display_area.window_container());
    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        window_container.identifier());
    ParseWindowContainerChildren(window_container, identifier.hash_code(),
                                 onChild);
  } else if (child.has_task()) {
    com::android::internal::pbzero::TaskProto::Decoder task(child.task());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        task_window_container(task.window_container());
    com::android::internal::pbzero::TaskFragmentProto::Decoder task_fragment(
        task.task_fragment());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        task_fragment_window_container(task_fragment.window_container());

    com::android::internal::pbzero::WindowContainerProto::Decoder&
        identifier_window_container =
            task.has_task_fragment() && task_fragment.has_window_container()
                ? task_fragment_window_container
                : task_window_container;

    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        identifier_window_container.identifier());
    int32_t task_token = identifier.hash_code();

    com::android::internal::pbzero::WindowContainerProto::Decoder&
        window_container = task_fragment_window_container.has_children()
                               ? task_fragment_window_container
                               : task_window_container;

    ParseWindowContainerChildren(window_container, task_token, onChild);
  } else if (child.has_activity()) {
    com::android::internal::pbzero::ActivityRecordProto::Decoder activity(
        child.activity());
    com::android::internal::pbzero::WindowTokenProto::Decoder window_token(
        activity.window_token());
    int32_t current_token = window_token.hash_code();
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(window_token.window_container());
    ParseWindowContainerChildren(window_container, current_token, onChild);
  } else if (child.has_window_token()) {
    com::android::internal::pbzero::WindowTokenProto::Decoder window_token(
        child.window_token());
    int32_t current_token = window_token.hash_code();
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(window_token.window_container());
    ParseWindowContainerChildren(window_container, current_token, onChild);
  } else if (child.has_window()) {
    com::android::internal::pbzero::WindowStateProto::Decoder window_state(
        child.window());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(window_state.window_container());
    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        window_container.identifier());
    ParseWindowContainerChildren(window_container, identifier.hash_code(),
                                 onChild);
  } else if (child.has_task_fragment()) {
    com::android::internal::pbzero::TaskFragmentProto::Decoder task_fragment(
        child.task_fragment());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        window_container(task_fragment.window_container());
    com::android::internal::pbzero::IdentifierProto::Decoder identifier(
        window_container.identifier());
    ParseWindowContainerChildren(window_container, identifier.hash_code(),
                                 onChild);
  }
}

IterateWalkStrategy::IterateWalkStrategy() = default;
IterateWalkStrategy::~IterateWalkStrategy() = default;

com::android::internal::pbzero::WindowContainerProto::Decoder
IterateWalkStrategy::GetWindowContainer(
    const com::android::internal::pbzero::WindowContainerChildProto::Decoder&
        child) const {
  if (child.has_window_container()) {
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        child.window_container());
  }
  if (child.has_display_content()) {
    com::android::internal::pbzero::DisplayContentProto::Decoder
        display_content(child.display_content());
    com::android::internal::pbzero::DisplayAreaProto::Decoder display_area(
        display_content.root_display_area());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        display_area.window_container());
  }
  if (child.has_display_area()) {
    com::android::internal::pbzero::DisplayAreaProto::Decoder display_area(
        child.display_area());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        display_area.window_container());
  }
  if (child.has_task()) {
    com::android::internal::pbzero::TaskProto::Decoder task(child.task());
    com::android::internal::pbzero::TaskFragmentProto::Decoder task_fragment(
        task.task_fragment());
    com::android::internal::pbzero::WindowContainerProto::Decoder
        task_fragment_window_container(task_fragment.window_container());
    if (task_fragment_window_container.has_child_tokens()) {
      return task_fragment_window_container;
    }
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        task.window_container());
  }
  if (child.has_activity()) {
    com::android::internal::pbzero::ActivityRecordProto::Decoder activity(
        child.activity());
    com::android::internal::pbzero::WindowTokenProto::Decoder window_token(
        activity.window_token());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        window_token.window_container());
  }
  if (child.has_window_token()) {
    com::android::internal::pbzero::WindowTokenProto::Decoder window_token(
        child.window_token());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        window_token.window_container());
  }
  if (child.has_window()) {
    com::android::internal::pbzero::WindowStateProto::Decoder window_state(
        child.window());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        window_state.window_container());
  }
  if (child.has_task_fragment()) {
    com::android::internal::pbzero::TaskFragmentProto::Decoder task_fragment(
        child.task_fragment());
    return com::android::internal::pbzero::WindowContainerProto::Decoder(
        task_fragment.window_container());
  }
  return com::android::internal::pbzero::WindowContainerProto::Decoder(nullptr,
                                                                       0);
}

base::FlatHashMap<int32_t, protozero::ConstBytes>
IterateWalkStrategy::BuildTokenToChildMap(
    const com::android::internal::pbzero::WindowManagerServiceDumpProto::
        Decoder& service) const {
  base::FlatHashMap<int32_t, protozero::ConstBytes> token_to_child;
  for (auto it = service.window_containers(); it; ++it) {
    com::android::internal::pbzero::WindowContainerChildProto::Decoder child(
        *it);
    if (!child.has_token()) {
      PERFETTO_DCHECK(false);  // TODO(keanmariotti): return error instead
      continue;
    }
    token_to_child[child.token()] = *it;
  }
  return token_to_child;
}

void IterateWalkStrategy::WalkChildren(
    const com::android::internal::pbzero::WindowContainerProto::Decoder&
        window_container,
    int32_t parent_token,
    const base::FlatHashMap<int32_t, protozero::ConstBytes>& token_to_child,
    const std::function<void(const com::android::internal::pbzero::
                                 WindowContainerChildProto::Decoder&,
                             int32_t parent_token,
                             uint32_t child_index)>& onChild) const {
  uint32_t index = 0;
  for (auto cit = window_container.child_tokens(); cit; ++cit) {
    com::android::internal::pbzero::IdentifierProto::Decoder child_identifier(
        *cit);
    if (!child_identifier.has_hash_code()) {
      PERFETTO_DCHECK(false);  // TODO(keanmariotti): return error instead
      continue;
    }
    int32_t child_token = child_identifier.hash_code();
    auto* child_bytes = token_to_child.Find(child_token);
    if (!child_bytes) {
      PERFETTO_DCHECK(false);  // TODO(keanmariotti): return error instead
      continue;
    }
    com::android::internal::pbzero::WindowContainerChildProto::Decoder child(
        *child_bytes);
    onChild(child, parent_token, index++);
    WalkChildren(GetWindowContainer(child), child_token, token_to_child,
                 onChild);
  }
}

void IterateWalkStrategy::Walk(
    const com::android::internal::pbzero::WindowManagerTraceEntry::Decoder&
        entry,
    const std::function<void(const com::android::internal::pbzero::
                                 RootWindowContainerProto::Decoder&)>& onRoot,
    const std::function<void(const com::android::internal::pbzero::
                                 WindowContainerChildProto::Decoder&,
                             int32_t parent_token,
                             uint32_t child_index)>& onChild) {
  com::android::internal::pbzero::WindowManagerServiceDumpProto::Decoder
      service(entry.window_manager_service());

  auto token_to_child = BuildTokenToChildMap(service);

  com::android::internal::pbzero::RootWindowContainerProto::Decoder root(
      service.root_window_container());

  onRoot(root);

  if (!root.has_window_container())
    return;

  com::android::internal::pbzero::WindowContainerProto::Decoder
      window_container(root.window_container());
  com::android::internal::pbzero::IdentifierProto::Decoder identifier(
      window_container.identifier());
  if (!identifier.has_hash_code()) {
    PERFETTO_DCHECK(false);  // TODO(keanmariotti): return
                             // base::ErrStatus(kErrorMessageMissingField);
    return;
  }
  int32_t root_token = identifier.hash_code();

  WalkChildren(window_container, root_token, token_to_child, onChild);
}

}  // namespace perfetto::trace_processor::winscope

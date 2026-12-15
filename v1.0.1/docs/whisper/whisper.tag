<?xml version='1.0' encoding='UTF-8' standalone='yes' ?>
<tagfile doxygen_version="1.9.8">
  <compound kind="file">
    <name>whisper_main.md</name>
    <path>/__w/R-TP0/R-TP0/docs/</path>
    <filename>whisper__main_8md.html</filename>
  </compound>
  <compound kind="file">
    <name>ggml-backend.h</name>
    <path></path>
    <filename>ggml-backend_8h.html</filename>
    <includes id="ggml_8h" name="ggml.h" local="yes" import="no" module="no" objc="no">ggml.h</includes>
    <class kind="struct">ggml_backend_dev_caps</class>
    <class kind="struct">ggml_backend_dev_props</class>
    <class kind="struct">ggml_backend_feature</class>
    <class kind="struct">ggml_backend_meta_split_state</class>
    <class kind="struct">ggml_backend_graph_copy</class>
    <member kind="define">
      <type>#define</type>
      <name>GGML_BACKEND_API</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>abeee6c51e2c60f6840ef78803798c21c</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_BACKEND_META_MAX_DEVICES</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa03ea2352546a3728d5583d6db9b6572</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_buffer_type *</type>
      <name>ggml_backend_buffer_type_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a45e0082421bea27ecdcc42069205ea25</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_buffer *</type>
      <name>ggml_backend_buffer_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ac470e97369fdc5bc8a143d40a43d637e</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_event *</type>
      <name>ggml_backend_event_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1ed804d3f4d1cb9e75bbf56b22052f2f</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend *</type>
      <name>ggml_backend_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a25e67abee0c9d9b8105bf6cc74925aee</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>void *</type>
      <name>ggml_backend_graph_plan_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ab07a0a0978680b99543d9de3d6aeffc1</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_reg *</type>
      <name>ggml_backend_reg_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a785d3e17f0af914c64b31f4dd8bd29ae</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_device *</type>
      <name>ggml_backend_dev_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa23dc30e782fab58a32456f5f51f7768</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>void *(*</type>
      <name>ggml_backend_comm_init_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0c280a3de5b24b0c5fe0df06731ba051</anchor>
      <arglist>)(ggml_backend_t *backends, size_t n_backends)</arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_backend_comm_bootstrap_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ae84a4e4be7de3d0937d757522bdedfc3</anchor>
      <arglist>)(void *user_data, const void *send_buf, void *recv_buf, size_t size)</arglist>
    </member>
    <member kind="typedef">
      <type>void *(*</type>
      <name>ggml_backend_comm_init_rank_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a51059dda7bd5de3bcbcddd660b40c896</anchor>
      <arglist>)(ggml_backend_t backend, int rank, int world_size, ggml_backend_comm_bootstrap_callback bootstrap_callback, void *bootstrap_callback_data)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_backend_comm_free_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a27e83fdd953ce9f8e6a3a7f40463b885</anchor>
      <arglist>)(void *comm_ctx)</arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_backend_comm_allreduce_tensor_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aacc9378edb9865dd5228bc3c2a22bf0e</anchor>
      <arglist>)(void *comm_ctx, struct ggml_tensor **tensors)</arglist>
    </member>
    <member kind="typedef">
      <type>ggml_backend_buffer_type_t(*</type>
      <name>ggml_backend_split_buffer_type_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad3fe1d805a146d10a07a10620f30c6aa</anchor>
      <arglist>)(int main_device, const float *tensor_split)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_backend_set_n_threads_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aedd55e1f6ce8c62e890535e8ad87da51</anchor>
      <arglist>)(ggml_backend_t backend, int n_threads)</arglist>
    </member>
    <member kind="typedef">
      <type>ggml_backend_buffer_type_t *(*</type>
      <name>ggml_backend_dev_get_extra_bufts_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aeed1975b1ebdad63d83b7bd650f47b8d</anchor>
      <arglist>)(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_backend_set_abort_callback_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a76e73e514d070bd2b78c22bf0fb3b1c5</anchor>
      <arglist>)(ggml_backend_t backend, ggml_abort_callback abort_callback, void *abort_callback_data)</arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_feature *(*</type>
      <name>ggml_backend_get_features_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>abeccb1e383d106756707b47baa29c1cc</anchor>
      <arglist>)(ggml_backend_reg_t reg)</arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_sched *</type>
      <name>ggml_backend_sched_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1b58595b15c0809f3f3d5ffed7319474</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_backend_sched_eval_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>afc64560c7d96639a0bd09932346af1ca</anchor>
      <arglist>)(struct ggml_tensor *t, bool ask, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_backend_sched_copy_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af2b4787257be4b1184d6101fe9c83387</anchor>
      <arglist>)(ggml_backend_t backend, const struct ggml_tensor *src, struct ggml_tensor *dst, struct ggml_cgraph *graph, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_backend_sched_realloc_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a3000951a7908e6bbb1358289eead2c2a</anchor>
      <arglist>)(ggml_backend_sched_t sched, struct ggml_cgraph *graph, bool backend_ids_changed, bool graph_size_changed, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_backend_meta_split_state(*</type>
      <name>ggml_backend_meta_get_split_state_t</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0e23aa415895c03b16639b5308b9057a</anchor>
      <arglist>)(const struct ggml_tensor *tensor, void *userdata)</arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_backend_eval_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adba61908a1d1b051d54d1bc09a336e5e</anchor>
      <arglist>)(int node_index, struct ggml_tensor *t1, struct ggml_tensor *t2, void *user_data)</arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_backend_buffer_usage</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9ac18ddffbc588ff4055160e9149e04d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_BUFFER_USAGE_ANY</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9ac18ddffbc588ff4055160e9149e04daec77b498829090988805539fc1f9fc00</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_BUFFER_USAGE_WEIGHTS</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9ac18ddffbc588ff4055160e9149e04daa317dd3444bb2e3642a97432b8c74663</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_BUFFER_USAGE_COMPUTE</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9ac18ddffbc588ff4055160e9149e04da4cb3168500f59a3249becbfcdb627af8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_backend_dev_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdaf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_DEVICE_TYPE_CPU</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdafa56b4d5f7bf895296845fe6349dce4705</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_DEVICE_TYPE_GPU</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdafa62c94ffef44c799d033ea720294481c2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_DEVICE_TYPE_IGPU</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdafa984f43b2ba0ac4347d1cc59eeb5df19d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_DEVICE_TYPE_ACCEL</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdafa1e0b12ae00059fda7228eee63b68409d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_DEVICE_TYPE_META</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd2fb5a526ecb6e6896266568246cdafaeb39ba05ae8ec40c0e8d220508725f6a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_backend_meta_split_axis</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892ed</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_0</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892eda3b337126173a5418acfdf2d8af587f16</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_1</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edad2ce95a14778d138e1ff568ddde74d3f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_2</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edaf1469a6549d082def34f2a4f802b7616</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_3</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edab4b030fff525548df2812c5cb1e248a7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_MIRRORED</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edac501b2658b1beaa4c3d11272bfdee5e5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_PARTIAL</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edabf4797c63938764de9654c65e9c7ca4b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_NONE</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edaf840544dc5479c940d5be8ff4cdde334</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_BACKEND_SPLIT_AXIS_UNKNOWN</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>adcd35cb79511067897be12f032f892edae2366fd3e76efe672ab3c762fb640fc5</anchor>
      <arglist></arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_buft_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a37ac33bbc64945b316d73edb5229a4a7</anchor>
      <arglist>(ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_t</type>
      <name>ggml_backend_buft_alloc_buffer</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a2c457badfe28d448567625b0d442415d</anchor>
      <arglist>(ggml_backend_buffer_type_t buft, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_t</type>
      <name>ggml_backend_buft_alloc_buffer_n</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad99b827b4ffcfb383ee4a245c7a1f240</anchor>
      <arglist>(ggml_backend_buffer_type_t buft, struct ggml_tensor **tensors, int n_tensors)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buft_get_alignment</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a51cdd3b587acf9866e865f8f160830ab</anchor>
      <arglist>(ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buft_get_max_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a116c18a44d318ede9fdd828d9770e776</anchor>
      <arglist>(ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buft_get_alloc_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a5c2b182d7e134f8328f562bf9f86089d</anchor>
      <arglist>(ggml_backend_buffer_type_t buft, const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buft_get_alloc_size_n</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aeed9936d77d88d7a51dfb17f1d624a91</anchor>
      <arglist>(ggml_backend_buffer_type_t buft, struct ggml_tensor **tensors, int n_tensors)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_buft_is_host</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a19f80578232c6b50d487c5124f8fb061</anchor>
      <arglist>(ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_buft_get_device</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a4344f524fc9f415cd3362632fcdd7330</anchor>
      <arglist>(ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_buffer_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ab9b9eb8142d4f07de6e626a8e1c5c4e6</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_buffer_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ac4888cbb06e12b8359ffdf1c451bd32f</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>void *</type>
      <name>ggml_backend_buffer_get_base</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1039cbdef5bf8d5bdba84bedf750eff2</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buffer_get_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ae3d54c585d0ab4ab3cc47b3e3f5b9020</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_buffer_init_tensor</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad07034127393c88447b127ff830cf4fe</anchor>
      <arglist>(ggml_backend_buffer_t buffer, struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buffer_get_alignment</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ac4cd4a31927d4ac858c566e19893bc2f</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buffer_get_max_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a68b963570b540f9f18fed6821f246da7</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_buffer_get_alloc_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a3a1b5805eeeca0550a83c22d9e558d65</anchor>
      <arglist>(ggml_backend_buffer_t buffer, const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_buffer_clear</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ac864144d5fbd152e7bae6b2d55a837b6</anchor>
      <arglist>(ggml_backend_buffer_t buffer, uint8_t value)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_buffer_is_host</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a14e1ccf84268aa88ca7ab0a085392f0f</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_buffer_set_usage</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a994c0759b2bccfc01462eea0f9a4e072</anchor>
      <arglist>(ggml_backend_buffer_t buffer, enum ggml_backend_buffer_usage usage)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_backend_buffer_usage</type>
      <name>ggml_backend_buffer_get_usage</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ab62be6d1dc67a4eb387b9dd626b9472b</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_buffer_get_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9579bbc9c8f9bdeb16454af1a19da21f</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_buffer_reset</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a94946d43597d929e21930a3fe964f96b</anchor>
      <arglist>(ggml_backend_buffer_t buffer)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_copy</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af8628fb04b66de1b539e99ae2d810a85</anchor>
      <arglist>(const struct ggml_tensor *src, struct ggml_tensor *dst)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_copy_n</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a500a984aa9742370659fc45ecca5b0a2</anchor>
      <arglist>(const struct ggml_tensor *const *srcs, struct ggml_tensor *const *dsts, size_t n_tensors)</arglist>
    </member>
    <member kind="function">
      <type>ggml_guid_t</type>
      <name>ggml_backend_guid</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a56bb5aa1098ec64cfa87342c1a2fc16a</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad6e352a2b918da14373af15791a6c024</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1e14505091fa5b7aad34ff41a0d92719</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_get_default_buffer_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0b268de97bc23367a0a7f4d4b4a6f4cd</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_t</type>
      <name>ggml_backend_alloc_buffer</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af9dfc75f2b441c0428e23c3b355ac589</anchor>
      <arglist>(ggml_backend_t backend, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_get_alignment</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a26b1e0bbfe1da7aac431cfab7a196801</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_get_max_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0a385d8bae2ebcfe611aafbdb5eaeb47</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_set_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a653526dcd78c69e5522a3f2240a2ed20</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_tensor *tensor, const void *data, size_t offset, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_get_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acf8e19db91ab514739fd67e38cf444b0</anchor>
      <arglist>(ggml_backend_t backend, const struct ggml_tensor *tensor, void *data, size_t offset, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_set_2d_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a73569fe681abc8407e7ab99b889434dc</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_tensor *tensor, const void *data, size_t offset, size_t size, size_t n_copies, size_t stride_tensor, size_t stride_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_get_2d_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a99a54302c152e0ab0d8a05f846988fbb</anchor>
      <arglist>(ggml_backend_t backend, const struct ggml_tensor *tensor, void *data, size_t offset, size_t size, size_t n_copies, size_t stride_tensor, size_t stride_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_set</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a3039efaffb6681775d02efb1543b1b47</anchor>
      <arglist>(struct ggml_tensor *tensor, const void *data, size_t offset, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_get</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a4f5e7a76378f9a603fa83068372a7c2a</anchor>
      <arglist>(const struct ggml_tensor *tensor, void *data, size_t offset, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_set_2d</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af14f278402dc1dfff65aaf2d31950d80</anchor>
      <arglist>(struct ggml_tensor *tensor, const void *data, size_t offset, size_t size, size_t n_copies, size_t stride_tensor, size_t stride_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_get_2d</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a49bb5396afecb5007a6e74d9a76cb7ef</anchor>
      <arglist>(const struct ggml_tensor *tensor, void *data, size_t offset, size_t size, size_t n_copies, size_t stride_tensor, size_t stride_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_set_n</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a75428a9b9c93350024f15e5e42fffcf1</anchor>
      <arglist>(struct ggml_tensor *const *tensors, const void *data, const size_t *offsets, const size_t *sizes, const size_t *data_offsets, size_t n_tensors)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_get_n</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a209d6c2f042f31dddd38e4fa70acb5c7</anchor>
      <arglist>(const struct ggml_tensor *const *tensors, void *data, const size_t *offsets, const size_t *sizes, const size_t *data_offsets, size_t n_tensors)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_memset</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a6de18fe4bdbf421cbaf3e7992dbb745a</anchor>
      <arglist>(struct ggml_tensor *tensor, uint8_t value, size_t offset, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_synchronize</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad0c6b8f73993df96421f3e7aa401b4cd</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_graph_plan_t</type>
      <name>ggml_backend_graph_plan_create</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af64f8afddda5d973283d88fcc5a53ab6</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_graph_plan_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1bb027ba49ccb63260781f7cfb2dee54</anchor>
      <arglist>(ggml_backend_t backend, ggml_backend_graph_plan_t plan)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_graph_plan_compute</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a94f3aa575e9253465ec2b0422e3dc945</anchor>
      <arglist>(ggml_backend_t backend, ggml_backend_graph_plan_t plan)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_graph_compute</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad53cd902c5304a3fc1afcdbe7e1b2f5e</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_graph_compute_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>abb63a995e5bfe28eae131644aaa1988d</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_supports_op</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a32deec0a7d112dd408bd3e3122a8ede2</anchor>
      <arglist>(ggml_backend_t backend, const struct ggml_tensor *op)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_supports_buft</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>add67dc2006957e4665ab4515c624c65a</anchor>
      <arglist>(ggml_backend_t backend, ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_offload_op</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ae7d966d7d4795b3460b0cfe93eb46b92</anchor>
      <arglist>(ggml_backend_t backend, const struct ggml_tensor *op)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_tensor_copy_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a92203a2f60a6a33dd89f98878b38b4bd</anchor>
      <arglist>(ggml_backend_t backend_src, ggml_backend_t backend_dst, const struct ggml_tensor *src, struct ggml_tensor *dst)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_get_device</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a837ad57321451ff27923b3f39c3765b7</anchor>
      <arglist>(ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_event_t</type>
      <name>ggml_backend_event_new</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a93469f330cb5c6aada0f5d5ba6b7b41b</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_event_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a73c036e8bbc5e3f102decd944d76cb8a</anchor>
      <arglist>(ggml_backend_event_t event)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_event_record</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a58344898258fb2dd22234484bfc7de10</anchor>
      <arglist>(ggml_backend_event_t event, ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_event_synchronize</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a327ee035673221197307b41dd93e26bd</anchor>
      <arglist>(ggml_backend_event_t event)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_event_wait</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad20a2cb95001b80cbcc930633ae9e420</anchor>
      <arglist>(ggml_backend_t backend, ggml_backend_event_t event)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_dev_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a7aec765391f7aeda076e2e35688d7778</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_dev_description</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aae772835f2bdd6c040a920b22e551677</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_dev_memory</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad226ea9b8b1a978eb55d77ee7387b739</anchor>
      <arglist>(ggml_backend_dev_t device, size_t *free, size_t *total)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_backend_dev_type</type>
      <name>ggml_backend_dev_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a8d8cc7e3c737523a7c87661381bbeb82</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_dev_get_props</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a792e5d53f983596739ddec99ef86b2ab</anchor>
      <arglist>(ggml_backend_dev_t device, struct ggml_backend_dev_props *props)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_reg_t</type>
      <name>ggml_backend_dev_backend_reg</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acfc6ee108b1f9ee2fa246ca801f0f7ad</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_dev_init</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa52f14e56162035a2071a53d2ab38bb2</anchor>
      <arglist>(ggml_backend_dev_t device, const char *params)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_dev_buffer_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a79cecb4937e084bf7061edfcc01b05d5</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_dev_host_buffer_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a4e4f8d8c31ab059209116427417be3cb</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_t</type>
      <name>ggml_backend_dev_buffer_from_host_ptr</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aaee2e4a4ac66379a2219a0db58ae8c7a</anchor>
      <arglist>(ggml_backend_dev_t device, void *ptr, size_t size, size_t max_tensor_size)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_dev_supports_op</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a6b571b9509baac989d9a3348f184b203</anchor>
      <arglist>(ggml_backend_dev_t device, const struct ggml_tensor *op)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_dev_supports_buft</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ae4147b1c4306703688853b9da1fe8e5a</anchor>
      <arglist>(ggml_backend_dev_t device, ggml_backend_buffer_type_t buft)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_dev_offload_op</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a66922d02aad615261af0e579052232a7</anchor>
      <arglist>(ggml_backend_dev_t device, const struct ggml_tensor *op)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_reg_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a8449904e8eac0adc80e50f944eb8d09c</anchor>
      <arglist>(ggml_backend_reg_t reg)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_reg_dev_count</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aaa3d9c5cb531f77647f083c83b48eeb7</anchor>
      <arglist>(ggml_backend_reg_t reg)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_reg_dev_get</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad954b3016e85bdc3ae3b348dcac0545b</anchor>
      <arglist>(ggml_backend_reg_t reg, size_t index)</arglist>
    </member>
    <member kind="function">
      <type>void *</type>
      <name>ggml_backend_reg_get_proc_address</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acd3734ba8e6f19aa58aeab17f81b5cf0</anchor>
      <arglist>(ggml_backend_reg_t reg, const char *name)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_register</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aafa2141283962e27b04dddb5d2074a84</anchor>
      <arglist>(ggml_backend_reg_t reg)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_device_register</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a934650c2f031908015a34f7d39d67e1a</anchor>
      <arglist>(ggml_backend_dev_t device)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_reg_count</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a814be8a46e5eb353c7a1c643d931f912</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_reg_t</type>
      <name>ggml_backend_reg_get</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a9353e18893302524600d97921dcd9398</anchor>
      <arglist>(size_t index)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_reg_t</type>
      <name>ggml_backend_reg_by_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad9a2a77adaff0cbde5c2cfb5fd8c3603</anchor>
      <arglist>(const char *name)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_dev_count</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a7193020893d31ffed07b8ce5b1941090</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_dev_get</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a5f028bfd0fbc73bf94b2bc770b5b5e82</anchor>
      <arglist>(size_t index)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_dev_by_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0e46c9e36c68976914d9b67f7107e8ab</anchor>
      <arglist>(const char *name)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_dev_by_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a89b6e21a86fbe25fa67ba731df658644</anchor>
      <arglist>(enum ggml_backend_dev_type type)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_init_by_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a164513ef2b618f77303c780d096c4544</anchor>
      <arglist>(const char *name, const char *params)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_init_by_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a82901eb8d88bac292e46e1ae5fb2ac9e</anchor>
      <arglist>(enum ggml_backend_dev_type type, const char *params)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_init_best</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a3581e414ea49d4cd430e4fe79c3ced60</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_reg_t</type>
      <name>ggml_backend_load</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a7b45d91379a7cde782ac6b2c86793dbd</anchor>
      <arglist>(const char *path)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_unload</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af252c4cf9e14b9287ca3164767dbcf84</anchor>
      <arglist>(ggml_backend_reg_t reg)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_load_all</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aef0755cf42228fd2f133c25820a7619d</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_load_all_from_path</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0b0ea5de54c0d0660aad1cd01a8ebcd4</anchor>
      <arglist>(const char *dir_path)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_sched_t</type>
      <name>ggml_backend_sched_new</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a2dc71dd2553a4df69389c4ebb6ef7ead</anchor>
      <arglist>(ggml_backend_t *backends, ggml_backend_buffer_type_t *bufts, int n_backends, size_t graph_size, bool parallel, bool op_offload)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1b127fff55fa28938a69cf8256fac639</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_reserve_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af1ba4538ee0e1e5fbf289e2f3d5c135c</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *measure_graph, size_t *sizes)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_sched_reserve</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad35a281064ef9d3dbaf3d3db42f8f86b</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *measure_graph)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_backend_sched_get_n_backends</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a01653cccf4e090164deccb75fb3bbdbd</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_sched_get_backend</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a236c442562dae724e0d15d6b1fac8ae1</anchor>
      <arglist>(ggml_backend_sched_t sched, int i)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_backend_sched_get_n_splits</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad4ebee7be19b721aa09319c6d8350f98</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_backend_sched_get_n_copies</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>acc5776e9462700e7328a53d15d917169</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_sched_get_buffer_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a69bae59b444c64af1217773e67e9397f</anchor>
      <arglist>(ggml_backend_sched_t sched, ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_backend_sched_get_buffer_size</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a0afd2859bdf2bc3a74d0dd833716c717</anchor>
      <arglist>(ggml_backend_sched_t sched, ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_set_tensor_backend</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a80a134b81c5d3a3dd7d0b602e156db56</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_tensor *node, ggml_backend_t backend)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_t</type>
      <name>ggml_backend_sched_get_tensor_backend</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a3804906a6b06bb70b8f2bb38a7815d85</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_tensor *node)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_split_graph</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a843068fe0174cb66b065f0ceebd45262</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *graph)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_sched_alloc_graph</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>abda1ef9c575a7425325197a47d396d80</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *graph)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_sched_graph_compute</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a2243e323a05968cc3f8f41d2133a7723</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *graph)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_sched_graph_compute_async</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ae02c603775804e4091125349ccab7877</anchor>
      <arglist>(ggml_backend_sched_t sched, struct ggml_cgraph *graph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_synchronize</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af14d49c9ee335d84b5fe99cafe057d26</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_reset</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ab4a9905c80320e08eafd9e1cea5ad0e3</anchor>
      <arglist>(ggml_backend_sched_t sched)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_set_eval_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1dda48e9064cfcc0dc9599173ee8fbd1</anchor>
      <arglist>(ggml_backend_sched_t sched, ggml_backend_sched_eval_callback callback, void *user_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_set_copy_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa50f23fcb8d4b010bf8814b13b3b720c</anchor>
      <arglist>(ggml_backend_sched_t sched, ggml_backend_sched_copy_callback callback, void *user_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_sched_set_realloc_callback</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a1cab0cb5eb6d240952cd55b6fadcc8bc</anchor>
      <arglist>(ggml_backend_sched_t sched, ggml_backend_sched_realloc_callback callback, void *user_data)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_backend_meta_split_axis_name</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>ad82ae577bbc5cc5ea772fd99281e9739</anchor>
      <arglist>(enum ggml_backend_meta_split_axis split_axis)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_dev_t</type>
      <name>ggml_backend_meta_device</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa96cf11c0e1963bac43101d16b415950</anchor>
      <arglist>(ggml_backend_dev_t *devs, size_t n_devs, ggml_backend_meta_get_split_state_t get_split_state, void *get_split_state_ud)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_backend_graph_copy</type>
      <name>ggml_backend_graph_copy</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a5e6c101ab08163583417ce94aa7e7245</anchor>
      <arglist>(ggml_backend_t backend, struct ggml_cgraph *graph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_backend_graph_copy_free</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a23946165e20d672ee61a7860bb8a257b</anchor>
      <arglist>(struct ggml_backend_graph_copy copy)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_backend_compare_graph_backend</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa614b3bc430fbc1951c862aa62055383</anchor>
      <arglist>(ggml_backend_t backend1, ggml_backend_t backend2, struct ggml_cgraph *graph, ggml_backend_eval_callback callback, void *user_data, struct ggml_tensor const *const *test_nodes, size_t num_test_nodes)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_tensor_alloc</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>af61542ec360e3d55dc6ab28ce293839f</anchor>
      <arglist>(ggml_backend_buffer_t buffer, struct ggml_tensor *tensor, void *addr)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_status</type>
      <name>ggml_backend_view_init</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a282a58f72e648c43fe2c5b07354752d7</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_t</type>
      <name>ggml_backend_cpu_buffer_from_ptr</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>aa2c4e17fb6346b5943cea9df71486b2f</anchor>
      <arglist>(void *ptr, size_t size)</arglist>
    </member>
    <member kind="function">
      <type>ggml_backend_buffer_type_t</type>
      <name>ggml_backend_cpu_buffer_type</name>
      <anchorfile>ggml-backend_8h.html</anchorfile>
      <anchor>a71ac7c45ff4c5516ab6437218f6da34e</anchor>
      <arglist>(void)</arglist>
    </member>
  </compound>
  <compound kind="file">
    <name>ggml.h</name>
    <path></path>
    <filename>ggml_8h.html</filename>
    <class kind="struct">ggml_bf16_t</class>
    <class kind="struct">ggml_fp8_e4m3_t</class>
    <class kind="struct">ggml_init_params</class>
    <class kind="struct">ggml_tensor</class>
    <class kind="struct">ggml_type_traits</class>
    <class kind="struct">ggml_threadpool_params</class>
    <member kind="define">
      <type>#define</type>
      <name>GGML_API</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae163328155aebce3388e71dd716b3f2f</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_DEPRECATED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adba625694a11f05c7ce169237d45cbcb</anchor>
      <arglist>(func, hint)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ATTRIBUTE_FORMAT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aba328e026ec29f91c752661bdace812b</anchor>
      <arglist>(...)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_FILE_MAGIC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aebed9feee6d702bd567383700043de96</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_FILE_VERSION</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab826ba4c66a5c1d433cb6e0f34dd4437</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_QNT_VERSION</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a983cee3cf4f67be7a4cbe69a20b4e049</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_QNT_VERSION_FACTOR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a341bd620e23a20d992a02309e8a3bf4a</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_DIMS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8c712c7a17be47c3081ad7d575487047</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_PARAMS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad9559ac3f639690818ee82719c5ac7f4</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_SRC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7272f277a130a721ad05d48fa5f05d63</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_N_THREADS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>accdd17817d818d58d69c4ad821446e7c</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_OP_PARAMS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac037838cb514efd4c6a52aca5b5792b1</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MAX_NAME</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac43c53955edb1e505256b0b4bc6c2d79</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_DEFAULT_N_THREADS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0c7ce9020620c750d7556e5e2a75cbf9</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_DEFAULT_GRAPH_SIZE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9e5cfef90d4e3b6476cab3bbd83c8245</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MEM_ALIGN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a977b909bbe6729cd74e2aa83dde219e1</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_EXIT_SUCCESS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac840066fc077f3375a1b68cf862c9c02</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_EXIT_ABORTED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a37df07353ca8fd219de04e0d78c2baeb</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ROPE_TYPE_NORMAL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a05d77627c7ba7c6f039ea53ab560487c</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ROPE_TYPE_NEOX</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae639f866bdfef98ae5c7617b5f9dd6b6</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ROPE_TYPE_MROPE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a320b91903d36be7a109e0ae77f476466</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ROPE_TYPE_VISION</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aed82669845c3d2180182458027fc03b6</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ROPE_TYPE_IMROPE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1e1b82250cb90231ee164367d2171684</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_MROPE_SECTIONS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4137501de39b1fe78c0b3e1c19eb0f98</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_UNUSED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab9680169808bb43d384418d1d40fd7d3</anchor>
      <arglist>(x)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_UNUSED_VARS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a65874d299376d3212ae38442d74d6373</anchor>
      <arglist>(...)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_PAD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae165d9bf53f14a87a7e96cd3a2df3ded</anchor>
      <arglist>(x, n)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_UNREACHABLE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af8884965aa6fca511618d8ae1d865d48</anchor>
      <arglist>()</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_NORETURN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a902e239c7b45140bf95afe6eb4b7c5b4</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ABORT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad12c4565031c5a3e4679abde421875e9</anchor>
      <arglist>(...)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_ASSERT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3769c247e96458732913cb062ceff751</anchor>
      <arglist>(x)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_LOCALS_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aed5a776c8c8a37676708760f05ff65bb</anchor>
      <arglist>(type, prefix, pointer, array)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_LOCALS_2</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4eddb7e3de5b88e2b137f1054871b355</anchor>
      <arglist>(type, prefix, pointer, array)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_LOCALS_3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2f9c7c1a3490524f4910cb37c31761fe</anchor>
      <arglist>(type, prefix, pointer, array)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_LOCALS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4e62d2154ceffa284f6f0d8e375bbc77</anchor>
      <arglist>(type, prefix, pointer, array)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_UNARY_OP_LOCALS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a919da96d8220cfede6584109e7397906</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_BINARY_OP_LOCALS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aecb3d0232c5a3ab4ce52c971c8cd7307</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_TERNARY_OP_LOCALS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a451ac76d33fce35cdd79aa80ee1098d5</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_TENSOR_BINARY_OP_LOCALS01</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a511560bf9bde602a8180369598cd06e5</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_N_TASKS_MAX</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1e70bfbf7dc9c00e7f8da63828ccc232</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>GGML_RESTRICT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a704921ed139f26ddead1a77b254d65be</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_abort_callback_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4099ce870406a44ec0cc0c875921c3d3</anchor>
      <arglist>)(const char *error_message)</arglist>
    </member>
    <member kind="typedef">
      <type>uint16_t</type>
      <name>ggml_fp16_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a954dc34e2ac6f8da867e7c9b961cbdc7</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>ggml_abort_callback</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afb49e20b5c3a27890a714f82b41b8ffd</anchor>
      <arglist>)(void *data)</arglist>
    </member>
    <member kind="typedef">
      <type>uint8_t</type>
      <name>ggml_guid</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac828dddbce3676152f5caf44c833345b</anchor>
      <arglist>[16]</arglist>
    </member>
    <member kind="typedef">
      <type>ggml_guid *</type>
      <name>ggml_guid_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3bee50180128199cbe9b223e005cbb7c</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_custom1_op_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3d9dc646f32d2aa99ee3b1dfe32f43ff</anchor>
      <arglist>)(struct ggml_tensor *dst, const struct ggml_tensor *a, int ith, int nth, void *userdata)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_custom2_op_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a08057e81bc8be5a7384871bca94a07f7</anchor>
      <arglist>)(struct ggml_tensor *dst, const struct ggml_tensor *a, const struct ggml_tensor *b, int ith, int nth, void *userdata)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_custom3_op_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af84c355976dc24272f411a4ee639418c</anchor>
      <arglist>)(struct ggml_tensor *dst, const struct ggml_tensor *a, const struct ggml_tensor *b, const struct ggml_tensor *c, int ith, int nth, void *userdata)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_custom_op_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a81c313cac270ac5371c5c325e7455abf</anchor>
      <arglist>)(struct ggml_tensor *dst, int ith, int nth, void *userdata)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_log_callback</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7a7be2713b5737d8e418961c41dbf27a</anchor>
      <arglist>)(enum ggml_log_level level, const char *text, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_to_float_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e517ec378a4275accb72d2b50af06e5</anchor>
      <arglist>)(const void *GGML_RESTRICT x, float *GGML_RESTRICT y, int64_t k)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>ggml_from_float_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afe54b8ba88ba577014f6d9e05becd05a</anchor>
      <arglist>)(const float *GGML_RESTRICT x, void *GGML_RESTRICT y, int64_t k)</arglist>
    </member>
    <member kind="typedef">
      <type>struct ggml_threadpool *</type>
      <name>ggml_threadpool_t</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a65378cd2a0af3cbfe14cc66dc0764ece</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_status</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a25b8976b70962cc9b52c3508eda235ad</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_STATUS_ALLOC_FAILED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a25b8976b70962cc9b52c3508eda235ada80fe0445773a0394a2792a9726971121</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_STATUS_FAILED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a25b8976b70962cc9b52c3508eda235adad304e0b5bcd4b5533a6ccb3c303e6510</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_STATUS_SUCCESS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a25b8976b70962cc9b52c3508eda235ada2ca89f294003a9d508d32dd79087223c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_STATUS_ABORTED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a25b8976b70962cc9b52c3508eda235adaa6be8964844007105224d4cafc3ff7c9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_type</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ff</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_F32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa43fc3f0592a787222046fb4cf2605831</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_F16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa816bc3c05f2d373ea1020a5129b4c45e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q4_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffaf56994a24094213bbcec9f017d5710cf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q4_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa88777b7f0965643e60b35f4c9c2916a7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q5_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa767d2b61ee9223bdba4154e557e8441f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q5_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffadc7e7b5ea739c21cc4531274a2be3b07</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q8_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffaca429d8163b59c13f4b274b1fbe483bc</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q8_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa09ae7df65c15d5c7f2721a45d6b84541</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q2_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa3f8cda72a36a63396bef4dbd8b3fa980</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q3_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa859116115e977e0d3935aa8f04a3d25c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q4_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffadf881d08f592856b764ab2f6d7123a9d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q5_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffad96b2a6c94ffeebbefa0e0700cffd81d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q6_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa85cf494845a1a28b3bc5c940f20a205a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q8_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa806045ac3fc1b0fc49416908d74640ab</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ2_XXS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffafcd60f7f1795564a8584f920a7dbb95d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ2_XS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffaa772c1ca1c8d1a2e52e9e4dcf60ef033</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ3_XXS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa45a19e7287fe2c0ff428582faddefbdf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ1_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa973a498feadadd274fe152f30bdcbb7f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ4_NL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffac1b1de5d04376f440b36c04c938cfce7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ3_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa640fe7f3ab505bb01461fb4f6f06b77c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ2_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa7fcb9d939cc4d56bed84370bf73510cd</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ4_XS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa00ba7aabf38aace5dc9d71a0e083919d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_I8</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa7fa0c0627d7e635a7f9157d90f39459e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_I16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa4763be7b6f3c18419b585263ab3e1d9e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_I32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffaceae923c5cf135cd4ee2c34d610c735d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_I64</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa7abd5c3a02c4600d648ae2d6759049b5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_F64</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa967ba66fb214bfe97b2e5dcd0f3a02e8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_IQ1_M</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa9189fd064aba92c15996d89bedeff8f6</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_BF16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa6764556b68b700dabc1d3599e290bd91</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_TQ1_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffaaadd955d9e53b031c5157989e27277bc</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_TQ2_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa5ab7bb67e0eaa8d2d94c8d553a225227</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_MXFP4</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa0cd21a6dee5f996f51c9ff6b12595914</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_NVFP4</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa2ab3af9c1e72c398a5c067a866c0e59d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q1_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa7abb6740a66056e46e7e70abe2bf71e3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_Q2_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffadbf750687b9e02cfc5143eb04fe2e955</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_F8_E4M3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffa24ca10a23d8449563163d26cc257e704</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TYPE_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f5db4faa296c99fcdd51cb4154df0ffadd16e943aba45e2674db90abfd75b81e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_prec</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0ef</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_UNDEFINED</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efafc3e3fae2b025e4fd85c1223f0971355</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_F32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efa2b7c9db4874f77e58978c5807e330968</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_BF16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efa1758ef55cedeb4986d2b016da8afc729</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_F16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efa816e56154258fd549c0700b468010dc0</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_Q8</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efad0fff903caa9575f8e1cbe3b1495f416</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_PREC_Q4</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa88b755ab74a5550cc83ecdfd7d7a0efadfd2c5979c1e9478de74cf16673d3b61</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_op_hint</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6e454d622db4014611ff73ac0529cf36</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_HINT_NONE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6e454d622db4014611ff73ac0529cf36af6d657c13c6e27c17eee6b2a0001a520</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_HINT_SRC0_IS_HADAMARD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6e454d622db4014611ff73ac0529cf36af978c28fb8650aea22593d7f3dc26a58</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_ftype</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_UNKNOWN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a8ca9a28a429fcdfb4408c62609c05061</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_ALL_F32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a98f2c30b2d20344c8aabf2414d04d851</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_F16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2ae6d4fdbd225510255389d0f360eaf1cd</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q4_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a9902177e961b4d045d7686e6c682b1b3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q4_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2ad2c1cbad167a353d107e8fd06e28f7cf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q4_1_SOME_F16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a19c0ca16a56e60dc1c6ef4bb8388e6a5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q8_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a60a3925a828e3d70ac35524fd8c5e656</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q5_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2ada7f26821c385ffdc30a4826f6cac37e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q5_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2affe4637968bcaf6ba2d300ec2392c6ad</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q2_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a3c55d18463599eb586251ee0d08ea03d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q3_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a29f67b1d4cf91b9dcdc15956bb5c8d35</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q4_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a503520fa0c4a0f1c18c8a55e7a3a3e18</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q5_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a98dad993f6e37f95af476a1fa7b457ab</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q6_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a5e4eea996331fef1452edc1bb1f17a4f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ2_XXS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a5695cf94c2f74e9c82ef999f8c32424f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ2_XS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2abe1e2ded53acca95b5832741e379b1aa</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ3_XXS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2ac814ca45dd4d8d1997550badae0e2aac</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ1_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2ab177b2fdcc6a0d37e27b84baf816fb96</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ4_NL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2af76d3b1e5f232aa9d8f97b786e88906b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ3_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a77920efbd899588f6a28b56bfe95b817</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ2_S</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2adc6935e6f82ecc7112fd3248433ab620</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ4_XS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a152c729d04cacc65e7aa70805f282f6d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_IQ1_M</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a6774f10ac9fb0bbc2e296edfe98dafc9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_BF16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2acc811e9ed6b69848481a0fb7b8052dcf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_MXFP4</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2add4512a2de300e76fafb21d6027028f3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_NVFP4</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a4cf146d37acaade0d304304edc06511d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q1_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a4da883b121bf48700b342f767a387ff7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_Q2_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2a248328521b9f232a3fb64beb44031fc1</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_FTYPE_MOSTLY_F8_E4M3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba87496796e2022217b6b0019ae17d2abc41ff2a2d02af79cb53a5c250fd5c2e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_op</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_NONE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a45ae24f3533beffbab4cf741eb55bbd7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DUP</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a0f29f2a9a630b61b103365fd9f3dfc75</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ADD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a4bb7b2ab9aea8e1f3dd4aeb36570107b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ADD_ID</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265adc5a2f14807b155c24496e2f903243da</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ACC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ae9a9bba5b788d3db6974871cf6c3a7e8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SUB</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5e1879f50769cfe22c70a149e48fb144</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MUL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a7e2aed98d8b79b88517547fc300e4c20</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DIV</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5a598d4617a69830e5f35d580da77699</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SQR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a333cf3ddb08a87b47026a6d79c1e427b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SQRT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ab5bc4c62eb70c4a1c9678e22fb39cfc5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_LOG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265abcde3f3fcdee199d26d24475ab40a60d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SIN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3af9917291d3fd4b5fbd874e898f52ec</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_COS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a13ea67e78854f03f67dab4cdf251ac7c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SUM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af3d0fad02b436a3794989b5336d2cce8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SUM_ROWS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265aa86f79b28d75a3bd2a44a6f069297e17</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CUMSUM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a9b206e06c1b61d7275160369a0591a0c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MEAN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3803bb7f08a8dbba96b24b2a0c1cf13f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ARGMAX</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a2d0915e42322a729cad282e160a9de41</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_COUNT_EQUAL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a7e87b6781f028cfe2c99d7376562b461</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_REPEAT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ac537a56dd2aa09dd4c5752c80928ffb3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_REPEAT_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ae77139a79c58bc5542c9dafb5b3f8394</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONCAT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a10852e402157e1499d48ee361da196b8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SILU_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a2190e43aeadfff5e0142c9dc041fe354</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_NORM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a836de8bd7c7bea909a503c96841189cd</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_RMS_NORM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a630047dc73a19d8af897c3ea2d100d9d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_RMS_NORM_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a7c455824063a460a935d681979d85a3d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GROUP_NORM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ab4862c2803e08c7199c4db7914691a9a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_L2_NORM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a6c9f7530ef010783c2b9842ea2a80fb9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MUL_MAT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a1d8db874a1d1bd3eaa8d10704797c8a0</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MUL_MAT_ID</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5dce358d6e637a145f922339dce8f12f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_OUT_PROD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265adace6c02e0bd8cf565ceb9788ee2ff9c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SCALE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265aa1dcf64f2686f308ec2694983c49387a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SET</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ae773055201289f124dcb9ece01fe0a82</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CPY</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a2c57c9df27d8f7dae78abc08dd851346</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a1952b4d2f9c936c2e37f79b8ec5659b2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_RESHAPE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af5a0f7bd05a801399ee8d2275d2fe7fd</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_VIEW</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a417ec01c960b658b698dced48e9d63ce</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_PERMUTE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a769c21c041ef46ad4b15a378f8c26360</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_TRANSPOSE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265aa9f8a85c6aa2dbb0908e3fd228598816</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GET_ROWS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5a098201905e49bcc05f2e81229ae1eb</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GET_ROWS_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3cf5b9301f434776087fb34eacaa8631</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SET_ROWS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af56faac825e3de921353513a591f421e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DIAG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a60a21c16e307e862a0854e53cbc4aa50</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SOFT_MAX</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a91723b298a633e7e38b80c9298a7eb23</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SOFT_MAX_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a39c6d598c589f0254cb6340bb7d287f7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ROPE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a11adf9e69fe17545950e46da3e7443f7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ROPE_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a1495efe7865546806fa1bcfc448626fb</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CLAMP</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a70ddac453241777d0da012f6d74020a9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONV_TRANSPOSE_1D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265afd0fbe0bf2903d8d453a3dff396ff766</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_IM2COL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ac58f50e6a1ff7e46d3f76b534e1157f8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_IM2COL_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3d8339bddd86983a787dfd42b5ed425f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_IM2COL_3D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a55e2d7d775c54757329aee33018f5a72</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_COL2IM_1D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265acd586968cf6d7da6fd2d327a8efbbda7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONV_2D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a16b8a14adf150e1c98a5183d70af9e63</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONV_3D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a068035b1b000d631271dfbbf077118eb</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONV_2D_DW</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a89003a90a7e699a22f6aba0299ea7f94</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CONV_TRANSPOSE_2D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a6f4b05509fd7908133dddee95b3e40f2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_1D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5c72f542b82ade8119a8ac5a4507356e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_2D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5f734c351c46293c7516cd900ed785d9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_2D_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a71d5034ac4794af067a0c091856258b4</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_UPSCALE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a6e41e52e63273a4b028cc58d499d21ae</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_PAD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265aa1fc340f2246ab71dcf1fcaae53bf04e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_PAD_REFLECT_1D</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5bca93dbf51eaa7c643f84658a24013a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ROLL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a4a10ed25d6f3888b09d22b25a7e7680f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ARANGE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5d742872a34c6e5f856abd8abb420273</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_TIMESTEP_EMBEDDING</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265abd4b64bc6bb0c94f778aa7708addfa6d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ARGSORT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a6d43e89f2ef61042dd243568f18c846e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_TOP_K</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a5620aa7a0bdba5996327568dfa1c7b55</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_LEAKY_RELU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a233f000804884795dadf7e21cc2095e4</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_TRI</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a9e8822d4e58b24cb31adfc649da99329</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_FILL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a74f73ffda87abf21086db79c1ae3d23e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_FLASH_ATTN_EXT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af9f4f3f63199a155722b6ae3c2beaaa6</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_FLASH_ATTN_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265abc3cf781e3afdf2426592046a683af62</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SSM_CONV</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a074ac7fcc36c6892b344b8212cb37b54</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SSM_SCAN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3b5a1ea752df76c34782d0458cf1c331</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_WIN_PART</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af4af2c45b66017a41de85a39d74793df</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_WIN_UNPART</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a86ebe343693e228f44f60a8cde319ac7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GET_REL_POS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a0d84337ce68432b1ccb13008679bad9d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_ADD_REL_POS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ad3bc8b73874909c51bfa377fb10538c2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_RWKV_WKV6</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a7a2e4e93aa693a5a043991b32c695854</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GATED_LINEAR_ATTN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ad4af0cf21ae4dd8b87729fdef2fa86a7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_RWKV_WKV7</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a9f251da2017b14eb0818796b12e3e05d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_SOLVE_TRI</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a487da600e0498eb261825193309e7f07</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GATED_DELTA_NET</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ad003d0ec3eab1207ba09506a9d79cb55</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_LIGHTNING_INDEXER</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a05f5248ebf489192a94cce36919bd992</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DSV4_HC_COMB</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a44836039d6aa8300de3c8005de2e4362</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DSV4_HC_PRE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a0b45336a02d79426100007005ab8e6bf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_DSV4_HC_POST</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a370439d9360724c1d21bc5226a56f8de</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_TOP_K_MASK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a169932309ba070d6a53a1e889da81647</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_UNARY</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a3c871d6b9da0c12284524a66e15c078a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MAP_CUSTOM1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a4bca63a20259a15dfaed2a0cd968b637</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MAP_CUSTOM2</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a9aa8accd5c752c6c7a7d4ca019bb762e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_MAP_CUSTOM3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265af59f6866b796d4f306242785a0825c6a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CUSTOM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265acf4df038747dc9609e9996943749ef8a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CROSS_ENTROPY_LOSS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265adb26b96ad95f3711d5d571bd66b05301</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_CROSS_ENTROPY_LOSS_BACK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a64e209f764c1e57b73b09ab258c04a55</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_OPT_STEP_ADAMW</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ab3931f31cbff23b612df881d408c0258</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_OPT_STEP_SGD</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265ad62f90d2e3b66b1fa7bbaa0e5ab11a5c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_GLU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a46d3a40c66fb13cb1fe50080a1aff910</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43beee4fa0ecff05f65724bab95fb265a195cb37d5a2c8817a95dd37671bf5118</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_unary_op</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_ABS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11ae8286309818b2adf79097c4a63d1ce0f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_SGN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11ad9359599f5bee02d827fc97ca00b9483</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_NEG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a858151a8fe1714cf2ce6535650c90fee</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_STEP</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a7ee6e007f2e0d405f482aee1b8825fd7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_TANH</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11abb2de338da18e1ed0e76e39c14236848</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_ELU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a91eaa62277287dae73efbcc535e6d78a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_RELU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a736c60ffa44721cef24753f36bf187c3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_SIGMOID</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a0b1631ff108567a07f204ad62c36569f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_GELU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a0888fce48157788e164c9ee75be62886</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_GELU_QUICK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11ae4df71350141545e1afff3479d226d22</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_SILU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a511d50bb16e21e10596200237330bf31</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_HARDSWISH</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11add2dad0fe46eacefa332c2c2c7df57da</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_HARDSIGMOID</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11aeeb585431fef203e5e6c6bcda82e8058</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_EXP</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a44190da305553e90398a99830785612e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_EXPM1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a42cf4ee07355eb066c22af0b9119084a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_SOFTPLUS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a800b280b34fd3da9764bd2fcc5147540</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_GELU_ERF</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a31733ccb3b805ba86c2527fae5b4c35d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_XIELU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11aa43f8127be99ec4e5577a81250ca8a90</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_FLOOR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a6d09b70431971d2d571312a47220d7bb</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_CEIL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11aab2628f65700288de7875f1664f19e5a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_ROUND</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a85b03bb4c9269fb49904ff504a90cfd6</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_TRUNC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a160c992b59f66aff156c96117f3ef10b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_UNARY_OP_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e08ee0e653534b2c55133d0e6e93a11a5254b50f09d4fffce5c20c479e8e71c5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_glu_op</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6ae</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_REGLU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aea8d333a895f39469c6428ec03584b52e8</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_GEGLU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aea724ce6d0f0fbb269a571be22e3f87a1f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_SWIGLU</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aeae4a6d61418f4cc77952c812103427646</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_SWIGLU_OAI</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aeac9f15d501201932a61700c7175ef3ad1</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_GEGLU_ERF</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aea5df7cb1bb51a2c612c44469ebc31a6de</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_GEGLU_QUICK</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aea1ecbdeb9d95416d7b4b5976404870aaf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_SWIGLU_CLAMP</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aeafc9a11e7cb9b2ddf98840f69e7647aa9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_GLU_OP_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea55a6880f22411e530cff533c94d6aea9813b6a28942d7530ecdd6d1188819f5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_object_type</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa4156bbb05b5471bfae9d4662c65874</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OBJECT_TYPE_TENSOR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa4156bbb05b5471bfae9d4662c65874a34471be3c0fd578adb1b8bb34dffcf87</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OBJECT_TYPE_GRAPH</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa4156bbb05b5471bfae9d4662c65874adb8338a3310c58cb857e86ee57bc9ed7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OBJECT_TYPE_WORK_BUFFER</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa4156bbb05b5471bfae9d4662c65874a82fc2b3aecaeed2622cc27e84996344b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_log_level</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_NONE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9ace3de247773c1293a92e418a7fcf1015</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_DEBUG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9a83ceeccc7d641489f5550abc8319cb88</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_INFO</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9a18a585fb6bb55170ffd07b2730d66b0b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_WARN</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9a3894a57b383b6f05bce4422f20394878</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_ERROR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9ad7610911e31bf3e370660bc07843c2c1</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_LOG_LEVEL_CONT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b436409b9c6561e28378928e15953b9ae2f7da7bc7f199bd7738162e511fbe7b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_tensor_flag</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TENSOR_FLAG_INPUT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3a4a3a83daff817f135b81942bbe82137e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TENSOR_FLAG_OUTPUT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3ad5ef79b11b85ee5752d2c2cec8733ac5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TENSOR_FLAG_PARAM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3a69d6e80c555e8cd7d82418c1f56311bf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TENSOR_FLAG_LOSS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3a7ee4dde539478ad659a5c19f5271942e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TENSOR_FLAG_COMPUTE</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae69a06e7377614e5e3813d19470527c3a8c35b407f6a6612192ff82da46c6cd7b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_tri_type</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00888c48096dc415f9598f0c9ad2b78f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TRI_TYPE_UPPER_DIAG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00888c48096dc415f9598f0c9ad2b78faab2319c28cde9642f72f4fe15b3ceb2e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TRI_TYPE_UPPER</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00888c48096dc415f9598f0c9ad2b78fa164460353f94897badff0d35db5b2e67</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TRI_TYPE_LOWER_DIAG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00888c48096dc415f9598f0c9ad2b78fae6bce9ac152f31c5cbdd0217d4da5503</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_TRI_TYPE_LOWER</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00888c48096dc415f9598f0c9ad2b78fa60e7ee961106d2c4b3cbb41447cf57c9</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_op_pool</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aad405a8cb1193e23af71367dc468b064</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_MAX</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aad405a8cb1193e23af71367dc468b064ac1cb0e3993c845839b697fd3758fc7ec</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_AVG</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aad405a8cb1193e23af71367dc468b064a15953f916f2d868001681740ea3b9535</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_OP_POOL_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aad405a8cb1193e23af71367dc468b064acc7f6ae00c127a48d04f1d50076cc578</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_scale_mode</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a299466c8abd7fe976d4cc88e5fb5e902</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_MODE_NEAREST</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a299466c8abd7fe976d4cc88e5fb5e902a321ab314b342cc9cff69ed6ebfc6b5c6</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_MODE_BILINEAR</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a299466c8abd7fe976d4cc88e5fb5e902a944748a2b7461a1da983643415e82d3c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_MODE_BICUBIC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a299466c8abd7fe976d4cc88e5fb5e902ac04e74b1d38076d62d1d7fd852ad38ce</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_MODE_COUNT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a299466c8abd7fe976d4cc88e5fb5e902aa45b9686fd46aa6a65e7b65e14402354</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_scale_flag</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a138745f85056846bf7d7f9c460807797</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_FLAG_ALIGN_CORNERS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a138745f85056846bf7d7f9c460807797aae62e65c7277c2b5c339f112abc847c2</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCALE_FLAG_ANTIALIAS</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a138745f85056846bf7d7f9c460807797a551b6a94349ec1466dfce1c0e3687492</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_sort_order</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5ae94dfc9235030e5e0cf1ceb12f12ab</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SORT_ORDER_ASC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5ae94dfc9235030e5e0cf1ceb12f12ababd0e10fa51597f87eb9fe68d01745f8c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SORT_ORDER_DESC</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5ae94dfc9235030e5e0cf1ceb12f12aba61ece9f2cbb00a612604e7f1f1ead084</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>ggml_sched_priority</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCHED_PRIO_LOW</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74baffa7c23524be8deaf8fa336e0f10be8a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCHED_PRIO_NORMAL</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74baadeea4e71b7025cbcf5bba15516b801f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCHED_PRIO_MEDIUM</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74bae9ec6fadb31d9046c47ba4688a52858e</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCHED_PRIO_HIGH</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74ba311e7efe98daa379bb6b4814d646ba11</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>GGML_SCHED_PRIO_REALTIME</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1a8f6bb8f3389277777ebfc9ef4ea74ba8c15f5797083c547a43e222371ac38e2</anchor>
      <arglist></arglist>
    </member>
    <member kind="function">
      <type>ggml_abort_callback_t</type>
      <name>ggml_set_abort_callback</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac22d1d2a895e7f8b57f1f5906082dc82</anchor>
      <arglist>(ggml_abort_callback_t callback)</arglist>
    </member>
    <member kind="function">
      <type>GGML_NORETURN</type>
      <name>GGML_ATTRIBUTE_FORMAT</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6f89740cb6d8d127ea60cfbdf7f429df</anchor>
      <arglist>(3, 4) void ggml_abort(const char *file</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_status_to_string</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a03ad4984696ef4cca5c646670dbf145d</anchor>
      <arglist>(enum ggml_status status)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>ggml_fp16_to_fp32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a06a9c7bbef9b9c89a9cee741478d019b</anchor>
      <arglist>(ggml_fp16_t)</arglist>
    </member>
    <member kind="function">
      <type>ggml_fp16_t</type>
      <name>ggml_fp32_to_fp16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae1d6d3fb3a40dd2133abdc516bc31cc3</anchor>
      <arglist>(float)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_fp16_to_fp32_row</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae13337b6ade30972fb03d474f162d444</anchor>
      <arglist>(const ggml_fp16_t *, float *, int64_t)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_fp32_to_fp16_row</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acba962ffed20ef278b104778c86ce815</anchor>
      <arglist>(const float *, ggml_fp16_t *, int64_t)</arglist>
    </member>
    <member kind="function">
      <type>ggml_bf16_t</type>
      <name>ggml_fp32_to_bf16</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac5d1c6e2f8304dbcdd8521a34ddea682</anchor>
      <arglist>(float)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>ggml_bf16_to_fp32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a12d9dce52981792d0317be8459eeaca3</anchor>
      <arglist>(ggml_bf16_t)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_bf16_to_fp32_row</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a155047002af6b83432f19ef709fd0367</anchor>
      <arglist>(const ggml_bf16_t *, float *, int64_t)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_fp32_to_bf16_row_ref</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af5b9ae74fc87e330aff9c5295c873de8</anchor>
      <arglist>(const float *, ggml_bf16_t *, int64_t)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_fp32_to_bf16_row</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7dad0f5408eaf229bc709c07fdcc9ccb</anchor>
      <arglist>(const float *, ggml_bf16_t *, int64_t)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_guid_matches</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3e9f691676d1fdcdc8bba7d8503f90de</anchor>
      <arglist>(ggml_guid_t guid_a, ggml_guid_t guid_b)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_version</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afd0e8fca5eaa4ffc16e8f27165ff652e</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_commit</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3a4d57bd470934720f9da271839b7046</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_time_init</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a57e4ba3bb8d7468bce1cc6e891bb0c76</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_time_ms</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5d9c72ac53ac9bfdec09796f6f638fee</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_time_us</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad1a06527c9f28a6823d616ec14450a32</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_cycles</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a67078c93b605c510b6ec6c0c8826db87</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_cycles_per_ms</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abdf71e5c2d89870022160817886d57c2</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>FILE *</type>
      <name>ggml_fopen</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a35ff69cd7ff7b8c053c62cadbd2df10e</anchor>
      <arglist>(const char *fname, const char *mode)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_print_object</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac09c3441920695fb43947226d2b6126b</anchor>
      <arglist>(const struct ggml_object *obj)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_print_objects</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aaa4c7342ba32d45193aeefb2b9ded164</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_nelements</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1d8356c15b4d4effd322a1fe300afea6</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_nrows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a41e49cd0e310fc451efbcfd61f42a47b</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_nbytes</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a601933f49e5ffd465b06738c056e30e3</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_nbytes_pad</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8d5c495aa757dd42e20a7b69963b2762</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>ggml_blck_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3de7c5c731a5fecaa3d7c12470f44dcf</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_type_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a50d2777340acb870a5346988755d444a</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_row_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab691b1038fa85270f94cf38e5e72f5ad</anchor>
      <arglist>(enum ggml_type type, int64_t ne)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_type_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1b5685eabd205f4fb64207af7037a81a</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_op_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9e193d93165afdf234f4aa74ef1a4a02</anchor>
      <arglist>(enum ggml_op op)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_op_symbol</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a42f2520481d672a76f4a2c0b3fbae64d</anchor>
      <arglist>(enum ggml_op op)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_unary_op_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2a1b1583f1a04e22f237ccf93a0db5a9</anchor>
      <arglist>(enum ggml_unary_op op)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_glu_op_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7790fe88323631401e125022734c4020</anchor>
      <arglist>(enum ggml_glu_op op)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_op_desc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa32a025d3a2d4545b88e780d949e8849</anchor>
      <arglist>(const struct ggml_tensor *t)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_element_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adbc4190ab2269c69b4f18ab1404529b1</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_quantized</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0ea35ca8972ec85366848bfd3c748c9d</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_type</type>
      <name>ggml_ftype_to_ggml_type</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aaaa339d1f1c63b04015a5bbd75a2d24e</anchor>
      <arglist>(enum ggml_ftype ftype)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_transposed</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a220e799fe1790c4875227cfde09920e6</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_permuted</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a514bedbd78bb9bcaa656240a4d6be057</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_empty</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afd8a47fc74c039d303e51742883cd9b0</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_view</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a15255d54197ae55cf77098952adf6d02</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_scalar</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac91d2bf677197d8658c1cc81723b0589</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_vector</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acfe42f2fa84f7a6b5fd8e1c3171e650a</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_matrix</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0614ec91f9e19e1c4f126ee3b3baf259</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a58140cdff162ac4cd0986b57b71b34c9</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_n_dims</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9979b3064269c9a3a022de5cd5b28786</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5bb2db1bf54be7141348e0a90bf97db9</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a20a3d8f7a2d61979be2a467563fc7138</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a618187acfcf01c56d23a540975fe87c5</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_2</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a507e92ebc42dbb189e719e177fc75817</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_to_1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adae18fa104e05dd28f301656aa5856b3</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_to_2</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3dcb35ce0de4c0b5358d4d00857bf5ef</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_to_3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4db81dc2ba04a7a15f6cd14735eebeb1</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguously_allocated</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad4c156e1db073cfebce168f33278eed3</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_channels</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9d4b819070bd64b857ae41f70bb19f02</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_is_contiguous_rows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a52ae87e1a141b2ea5121002735e1e990</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_are_same_shape</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aed3d37c3838a9e5fe3fb7ec9784712dd</anchor>
      <arglist>(const struct ggml_tensor *t0, const struct ggml_tensor *t1)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_are_same_stride</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad1ff9eebdb59ee92d51f7ca886c7d7d6</anchor>
      <arglist>(const struct ggml_tensor *t0, const struct ggml_tensor *t1)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_can_repeat</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8169cc780514ccfd5b4429f153a3c354</anchor>
      <arglist>(const struct ggml_tensor *t0, const struct ggml_tensor *t1)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_tensor_overhead</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3ed5a7fa41434c66ea124ee84c76b3ba</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_validate_row_data</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0c3dcce7f28fc4eb2ebdf69d907aea01</anchor>
      <arglist>(enum ggml_type type, const void *data, size_t nbytes)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_context *</type>
      <name>ggml_init</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a90c005941ccbc526949bcb786160959e</anchor>
      <arglist>(struct ggml_init_params params)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_reset</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa8e7a8b513d32397cbb48ccfbd91db5f</anchor>
      <arglist>(struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_free</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a786b15df41790293c819c8535f7d542d</anchor>
      <arglist>(struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_used_mem</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad57f9d77058cafc1fc2a654c90d1ea47</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_get_no_alloc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a974dc917148b4de88456f542316bebf6</anchor>
      <arglist>(struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_set_no_alloc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a27094c1e24bdc9c87459ef297c855021</anchor>
      <arglist>(struct ggml_context *ctx, bool no_alloc)</arglist>
    </member>
    <member kind="function">
      <type>void *</type>
      <name>ggml_get_mem_buffer</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af30131754e3f01a561e9294d2ec332eb</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_get_mem_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1e90ad384dd38a71e3726b28205491fd</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_get_max_tensor_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a58a709748cbada69cba0788c854a5929</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_new_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aaabddcc042dbc37956446ac21bad58d1</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int n_dims, const int64_t *ne)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_new_tensor_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a17dc011607559baab4ec8be3dc7f6efc</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int64_t ne0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_new_tensor_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a29900639e8ec9a6cf595794e23f59eb8</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int64_t ne0, int64_t ne1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_new_tensor_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad0c9a3018c1326c465ce6ada66e3546c</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int64_t ne0, int64_t ne1, int64_t ne2)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_new_tensor_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae8dcef8020a488d01fd7179603940c96</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3)</arglist>
    </member>
    <member kind="function">
      <type>void *</type>
      <name>ggml_new_buffer</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a48ff1f51bcd6521b4643fadcef8f50e7</anchor>
      <arglist>(struct ggml_context *ctx, size_t nbytes)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dup_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aff78331aeaba75749527f9a8fbd4026b</anchor>
      <arglist>(struct ggml_context *ctx, const struct ggml_tensor *src)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_view_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6d24d175e15e19b0b0d11da8343e3e9a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *src)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_first_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a76422208a0f1e76191fb0f724e27439a</anchor>
      <arglist>(const struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_next_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6929747977398153f2d6e1419a44e406</anchor>
      <arglist>(const struct ggml_context *ctx, struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a11cde4f781024c8c3cabac77472ac951</anchor>
      <arglist>(struct ggml_context *ctx, const char *name)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_unravel_index</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a89179495a9e93858951582b20dbe74c4</anchor>
      <arglist>(const struct ggml_tensor *tensor, int64_t i, int64_t *i0, int64_t *i1, int64_t *i2, int64_t *i3)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_unary_op</type>
      <name>ggml_get_unary_op</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a69560803a77707e3447d5b3997149783</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_glu_op</type>
      <name>ggml_get_glu_op</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a92f50c936ccc5e6c58b98dd901b4a832</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void *</type>
      <name>ggml_get_data</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a61bee4008a6a6036fd309ccefeba9292</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>float *</type>
      <name>ggml_get_data_f32</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af96c7de149a9dab3bc48b7d9b70c4ad8</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>ggml_get_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a683a99d835805e71bdc08fa9f56b16f2</anchor>
      <arglist>(const struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7303ebc48b0842d822063b5ad21cf93f</anchor>
      <arglist>(struct ggml_tensor *tensor, const char *name)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_format_name</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a34800e4029f070072681f3316853aebb</anchor>
      <arglist>(struct ggml_tensor *tensor, const char *fmt,...)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_set_input</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6bd6e436a72424f78bef2d6ede2baa3c</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_set_output</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a53c4d16a6513d3db60af40611dbb7f24</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_set_param</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad645272f9f6e509d07425b317cf3786b</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_set_loss</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a627e90d924a7ced1a909dbda40a27626</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dup</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa304ee6fced02837a6f4a6a9926111e7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dup_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5f2ccdf673cf205f51643e7a8a439038</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a721bc4c0dbace7a764961274f5f9612a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a783f5cd7508ac0c7952dba70adc200df</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add_cast</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a77024a63815ddf9ce67e2ef22e9fc87f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add_id</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af6a1e4051c9527486669713b0fbf0f54</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *ids)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_acc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a64109f39b2cf682611806d911688b1b6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t nb2, size_t nb3, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_acc_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8c384e0a1ef9367f0540f8bd4e9ef41a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t nb2, size_t nb3, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sub</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a29673a51b51e8325b54596578be62a70</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sub_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a306e9eef20c7c6a69fa9e83219f2b718</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_mul</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af5dc6b0d02157dc80986fe4d2fc96b87</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_mul_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa79d300d8ba44854395679f5527093af</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_div</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af6a276e1698b02282f01d6ca354906a7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_div_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a48d427cf0f92d97359fdd271752c0dc1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sqr</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a06d70bb9ecc47d6bd2293e20819f33e3</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sqr_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9f1b25f39a4243163c3f5cab27786d28</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sqrt</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4db30858c9e4631c87ff1c5368d657f6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sqrt_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afcfae6ef1b5ec2f59c06590943a39cf8</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_log</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad52baabf312ded0a83661ecf48a78237</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_log_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae65372627371a6976f293612a4988d99</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_expm1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a468b88d2afc0e6fc69ab9a776f02abf0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_expm1_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a08b1c234c01aa5eede20b3c2d182fc70</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_softplus</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a51f443fdbf6e9fdd9c60e09e3a503968</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_softplus_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>add72dc99bd2e205ca873debbf4e5fbfa</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sin</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aabb24cf79aaad3cfc30ab75836303c36</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sin_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a36ccec610e6b921d64f7a9b689541781</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cos</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a14a6d4aa66c178dcd98235dcdcb7ed7e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cos_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9e236d9dc41ae038a6b7f489d96d2333</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sum</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8ef0259190ee166b4139109608f775a5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sum_rows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3becdc1929ba9e87dcdb6da3b067a70f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cumsum</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a67b531e6df6885cd683f4fbb3732abb7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_mean</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a710d9f2bf59629f9e02bd757f0566aba</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_argmax</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2e987e09594540cf1de6efc0b90289a2</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_count_equal</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a34143163c7bbfda009a3e7307e8d4ef9</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_repeat</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7f01db68ab8daf2aa962526284763b71</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_repeat_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab4bae16c76b62020a4018647072dab33</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_repeat_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a816f9d21fc1cfdcaec940da340db1c0d</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_concat</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7cc9f719f376a67ca36bbac7be171479</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int dim)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_abs</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5bc09b503ecb518285d6f092bac18613</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_abs_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa596eb16c5d1919756352c53a7a662f7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sgn</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac5e36d71c2537b5f29f84c9b9ba17681</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sgn_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ada14dab2cae640d50f4e6f209ecdb215</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_neg</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af6962b85e6a3e36d871603f1bec054c0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_neg_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aeee8f3ef6261e72ee9e73bd7cf3a47fd</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_step</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a72a7582d7e37710ff09fa1270b03ede1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_step_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8b2892238581674193b71a2888d1db15</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_tanh</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a228706e59a1d4267945c1cfaa33e1245</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_tanh_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aabc5c30c2470363bad90b2fdee825c35</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_elu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a94b65ac82e7e7279cc2eee60591b2b39</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_elu_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2a8cb67b3794fb9029544e501b610bd8</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_relu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8338d8814574950cbca1086711855e3e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_leaky_relu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae48c62f518e5e5bc040dc8c523af8423</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float negative_slope, bool inplace)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_relu_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac4b5c4153988325becebdcea63c2de3f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sigmoid</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aec72a918e4e4e06131c5c53b880170f1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_sigmoid_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5e7ade7e5bb1f32dc133bbec1125aa73</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1795306b52d066fa277a1d418d4a8552</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4d758929460358693744aeff45a07c81</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu_erf</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4e21cf0d9ad322485ac6d7d338bbd806</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu_erf_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2307ca861cf37ddf62c441b336cb07d5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu_quick</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9948f620bbb7f53c29a9cb46f9eee87f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gelu_quick_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aeced374db71ebf6f43ecbf7860c3bafe</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_silu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af7eed42dad4597d8e7da6a76e1656f0a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_silu_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abe24ee38aa416d2a9cd3cf688866a2ae</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_silu_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a758fbc595358ff415fceff52e42c3919</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_hardswish</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a84205724d23556681c1cf04a1f6f0f5b</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_hardsigmoid</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afc3244b07e1aa2bfdfdefbe9acef5bce</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_exp</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a080d6b9aaa6f46b6d83d1a599ec1bd7d</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_exp_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a97965cda211b69ac128c4d6ae1c81d3a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_floor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad9824f2057e9dd184dc55ff473567dc5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_floor_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aed58475ce42eb4d61134d1f17f53e4be</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_ceil</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6d69084df9f13ee37e531f432a8fe4c7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_ceil_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a60523cb863f37d8827f8d980f16e00d9</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_round</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af36c8e157ab489c0801541d65aa40d04</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_round_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a183622ef987eb5b5f40f6dc045f8c733</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_trunc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1f93c51f2de5b2202360659c12156f42</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_trunc_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5a6f6c12fb1847d29e4068eff337bd47</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_xielu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>add39655388c9f027969241b463317a8b</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float alpha_n, float alpha_p, float beta, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_glu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a37bc83c4c9c36e63ddd036ece79bab3d</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_glu_op op, bool swapped)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reglu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acecacc4baf96feb9dfbe8922342d2ac8</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reglu_swapped</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a085a8fc740dbf5891220a05f65a030a9</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af79c7c0027739840b1647adf87c3686d</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_swapped</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0390875b7f76904e3a36aa1906162b19</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_swiglu</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad3af5d7d7a63a5ad2c48743edf005c25</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_swiglu_swapped</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a72cb08d1d18755f5fecb375e8a65c4ff</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_erf</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a14666b7d9f1bd2344590216fd7357a18</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_erf_swapped</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a95115fbe14bcc7dda653a8e4f681ecdd</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_quick</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea84c48de4ce862f8800e24ff0fbac7c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_quick_swapped</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3e63005dd074b60748a6b1e507fffd18</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_glu_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa446426c3412d44a0f75e4ec0515523b</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, enum ggml_glu_op op)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reglu_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3889ae5a40fd8e2d015264bdd68418ed</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a647633ee8b62f095c0f9849a76e97b2e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_swiglu_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9c4b2c8c7ff32e6e2504b9d48a23d4d0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_erf_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa15b4012c6b63ddc2470ee65b50c7029</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_geglu_quick_split</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>accc28a1753bd14eda8b3033794052578</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_swiglu_oai</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa4c5b0e809738a78e7419149337e469</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, float alpha, float limit)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_swiglu_clamp</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7e3a38c7d9ac8d17a7e2cfd5f9a5dea7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, float limit)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_norm</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a53a7732f9a53110acc1f230d6661161e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_norm_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad19f50f924a54a71a1189152020ac6d8</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rms_norm</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a00de35edc6acfd53aede24d39210a9f7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rms_norm_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac8ce29aed52657178d2862dd32eee6b1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_group_norm</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a069a31e9f54d2f18bba0083f7a9a263a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int n_groups, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_group_norm_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3236d1dd9b1569318ebd5563adda389f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int n_groups, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_l2_norm</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4026a5745985bdc18d6f44b993c96951</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_l2_norm_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afeb4fa6a1c6b7f53d100d733fd2fc5a0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float eps)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rms_norm_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5df417da1037dd9be78273241e6d6485</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, float eps)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_prec_set_acc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abc01417305033ace148cc02c00644f4b</anchor>
      <arglist>(struct ggml_tensor *a, enum ggml_prec prec)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_prec_set_src</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4ba3da8209b73dc84455a36466e0a092</anchor>
      <arglist>(struct ggml_tensor *a, enum ggml_prec prec, int idx)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_prec</type>
      <name>ggml_prec_get_acc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5814d43d224709af70b934c90cc5d1c6</anchor>
      <arglist>(const struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_prec</type>
      <name>ggml_prec_get_src</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3ff44e2ffd8b69e8fcb432e69d405e5e</anchor>
      <arglist>(const struct ggml_tensor *a, int idx)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_mul_mat</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a50ecb9aeafa227f0a9502097e352ff01</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_mul_mat_set_hint</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a16c9dce5c87c9e98669d006a7d8289d0</anchor>
      <arglist>(struct ggml_tensor *a, enum ggml_op_hint hint)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_mul_mat_id</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab1d46bd7f03ffc3b3c62fba2c01cc468</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *as, struct ggml_tensor *b, struct ggml_tensor *ids)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_out_prod</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af6dba3683ef08efad6202d2608b8e290</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_scale</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8fc166b4748f27e1d9a5c150853750ec</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float s)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_scale_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a502aba76449ef09ee0ee8deb49169fda</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float s)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_scale_bias</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab7b5b619887826d7098cef2633fa1901</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float s, float b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_scale_bias_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9a6723af79a137fe105d65c3dd23c3c6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float s, float b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a236dd6927f48e4f54f375ebb180d72c2</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t nb2, size_t nb3, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a591e9d3171335961ceab72e9a5e99fef</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t nb2, size_t nb3, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adc413f8e628673ac7d352b33091a9b9a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_1d_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af4e821e07834b16194663b1e599f5570</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a12f0a82106d3ebe4f45a4ea1ec4d5234</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_2d_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a73c33f988b08833f7cfc2b79f450bbff</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, size_t nb1, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cpy</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abaf585de838e1502686f7d7d60782522</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cast</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abd24f52e7ca1959dda2fd707c2ee0353</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cont</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9834e24d7afa1792eba68d9741daf28e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cont_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3495adf6051dbe66bbb6ba1710d488ce</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cont_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aeec07fd09ffc3f09ebfa35e7ad15fdf4</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cont_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad25f25724f4b3c1ebd6fa02b5c2600b6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cont_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1be3e3221adc7f2d932242b6994b68bb</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reshape</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a841764fe817ccc551241ad6da942b76e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reshape_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5e790e268da5dd42d9244c8413bdfb6e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reshape_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6fc954687a3ea31cfcb6f1f47b3ab69f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reshape_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a49069e705e4d53632ebfe87defc67b03</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_reshape_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac7baa8651471732bd411189d342a4ab0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_view_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5c5300f8294acea80179451d76ff0e43</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_view_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad56e8e0733889bbba7cec87bcb58eebc</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, size_t nb1, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_view_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6e75f96d640fac4ca6e6dc667a7ae173</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, size_t nb1, size_t nb2, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_view_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a45dc7381b2500c36d1f1e2ee6281cfec</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3, size_t nb1, size_t nb2, size_t nb3, size_t offset)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_permute</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad8326050ff09b78d7be6d1d81913d505</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int axis0, int axis1, int axis2, int axis3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_transpose</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a552b2a5d6951362bdb963a01c962ad33</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_rows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae74a5b6f2d7cbcf17dfc52367aa64ecb</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_rows_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa9b131fd3f5dca3961429947d9214016</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_rows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4df836ada8f97111599721d37d70a987</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_diag</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae004d38ee10217aba9b46c92d37ddea5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_clamp</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7e3d898c45c9829d4ef51be0941feed7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float min, float max)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_clamp_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae79c6af1285a286a7f656f117716f324</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float min, float max)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab216ab5c247b1f3303f2e903abae3b38</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a34c3f6805751f38e0144c5ad6f6477e1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max_ext</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9259ed10b1608c368bac439ee8d5b9fc</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *mask, float scale, float max_bias)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max_ext_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a70ac976b1d0d233fd28439b11e7e52b7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *mask, float scale, float max_bias)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_soft_max_add_sinks</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad47625a798876bd916ca3625eb6f9a64</anchor>
      <arglist>(struct ggml_tensor *a, struct ggml_tensor *sinks)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max_ext_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abb7805839a94a8bfe68931ac4e765180</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, float scale, float max_bias)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_soft_max_ext_back_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad700e4ea969c2cee714bcfd091653607</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, float scale, float max_bias)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a60f1f0568432e39a7f8873067aee1fe4</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int n_dims, int mode)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aac8e59944428277f3bb394880913909c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int n_dims, int mode)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_ext</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a65c4eff20d0167df7b1cf0ed763fc3f3</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_multi</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a812c08dc81db059d17faa294cb5d6d16</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int sections[GGML_MROPE_SECTIONS], int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_ext_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a53e60a4a2b608e19a7e7302ef9cb9209</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_multi_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa34b0ad53dabaf4866b15bc0c5fcc3d1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int sections[GGML_MROPE_SECTIONS], int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_ext_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af67305cd392025f5dacae69bc05a7372</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_multi_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5e404e3e295fd13e78ffa58509b7a950</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, int n_dims, int sections[4], int mode, int n_ctx_orig, float freq_base, float freq_scale, float ext_factor, float attn_factor, float beta_fast, float beta_slow)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_set_offset</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a138f13ef861a0c80addf93a42d72b4d4</anchor>
      <arglist>(struct ggml_tensor *a, int n_offs)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rope_set_truncate</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a56bcf8f71b403dfa6b29ef7b7c27e075</anchor>
      <arglist>(struct ggml_tensor *a, bool truncate)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_im2col</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a16e366d442938c79ded5b40080ccd447</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int s1, int p0, int p1, int d0, int d1, bool is_2D, enum ggml_type dst_type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_im2col_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4ea6c091635b6c59386bafbb62d36124</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int64_t *ne, int s0, int s1, int p0, int p1, int d0, int d1, bool is_2D)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_col2im_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9e5b695e95c1991e0a6ae53b5cbf9e38</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int s0, int oc, int p0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7b09112d2ef948d73be62042f1a9ce4e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int p0, int d0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_1d_ph</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ac6ed21b6236522480bbd7dbf0d1f6bac</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s, int d)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_1d_dw</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6efed7e8a1c85a8f688e68cc817da467</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int p0, int d0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_1d_dw_ph</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab882853c3a6ad77bf7a475a7b28fc559</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int d0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_transpose_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a55dcaab466f28a0034c314521c3f94d3</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int p0, int d0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7c6661814cb9843fc85c17d000619a84</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int s1, int p0, int p1, int d0, int d1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_im2col_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a79011b519558507374031d17460cfb70</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int64_t IC, int s0, int s1, int s2, int p0, int p1, int p2, int d0, int d1, int d2, enum ggml_type dst_type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_3d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aaa85ad7e1eb01de3556aebeff6d8ceae</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int64_t IC, int s0, int s1, int s2, int p0, int p1, int p2, int d0, int d1, int d2)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d_sk_p0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aae7575f403fe0e37cd1366ece563f32c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d_s1_ph</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa959e19559713cb9a4fdc0c08cff7db</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d_dw</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6cff42399f5231b2ce3ee5eaf0908848</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int s1, int p0, int p1, int d0, int d1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d_dw_direct</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa190d493620b6dcc63bf7e8d5e33d80</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int stride0, int stride1, int pad0, int pad1, int dilation0, int dilation1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_transpose_2d_p0</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad45fde1b5fad61a0cf4b1b70ffc119b1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int stride)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_2d_direct</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a44364591323fb75ed9b577986c5f299a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int s1, int p0, int p1, int d0, int d1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_conv_3d_direct</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a6a435f0be22518806b9295727140ba22</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, int s0, int s1, int s2, int p0, int p1, int p2, int d0, int d1, int d2, int n_channels, int n_batch, int n_channels_out)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pool_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a35921baaac13e8c33f6f408a562d0824</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_op_pool op, int k0, int s0, int p0)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pool_2d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a23f7ffa436f62517542c4ed949fb20e7</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_op_pool op, int k0, int k1, int s0, int s1, float p0, float p1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pool_2d_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a94de035c64634fd34b24ceb675bac6c3</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *af, enum ggml_op_pool op, int k0, int k1, int s0, int s1, float p0, float p1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_upscale</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3bd3f2716589b78464cb5d5dae437423</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int scale_factor, enum ggml_scale_mode mode)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_interpolate</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8509993f3acdfe1c021723b66524ad4c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3, uint32_t mode)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pad</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a929bd761f7261a629f716eb1ab96e01a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int p0, int p1, int p2, int p3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pad_circular</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a976614e7068b78ce0af1f4d9ab6a3aef</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int p0, int p1, int p2, int p3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pad_ext</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a794ec0f840f83d8a04d97c6c39f1ddab</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int lp0, int rp0, int lp1, int rp1, int lp2, int rp2, int lp3, int rp3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pad_ext_circular</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acaca3dc7a1b922d924fb10df1ef3bbab</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int lp0, int rp0, int lp1, int rp1, int lp2, int rp2, int lp3, int rp3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_pad_reflect_1d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a79f487e6391639d98bf1c5e99446a9bd</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int p0, int p1)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_roll</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5f8a01e39b1f24780cc6ee25b08aa835</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int shift0, int shift1, int shift2, int shift3)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_tri</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a85899544549c2bc6805ff11af16e94c0</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_tri_type type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_fill</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a91d8e85409dbea7ed7d56effa9119f61</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_fill_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0e58259e6cbd7d3670222a464626c8a5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, float c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_timestep_embedding</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ada9a820617be41eba8a50e94185bdd8e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *timesteps, int dim, int max_period)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_argsort</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a71ea851333822d0d50c4f27d08e0cb63</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_sort_order order)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_argsort_top_k</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0f26aabbcc16ebb235d2e68e52cacf36</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int k)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_top_k</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a12862a17e21adddea0ba382a2eaa0aa9</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int k)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_arange</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab94ca70f09204a5aba289b6360742bb7</anchor>
      <arglist>(struct ggml_context *ctx, float start, float stop, float step)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_flash_attn_ext</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a33ca5a1d2bec1de92363e9329c3c4299</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *q, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *mask, float scale, float max_bias, float logit_softcap)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_flash_attn_ext_rows</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aef9fec94c549e2206cfbf93fb067a4cf</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *q, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *mask, struct ggml_tensor *kv_rows, float scale, float max_bias, float logit_softcap)</arglist>
    </member>
    <member kind="function">
      <type>enum ggml_prec</type>
      <name>ggml_flash_attn_ext_get_prec</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3ffb189769ac93c617bdb5835de0db4e</anchor>
      <arglist>(const struct ggml_tensor *a)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_flash_attn_ext_set_n_kv_max</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab0a8c8958bf4550f82643bcda0e60e6e</anchor>
      <arglist>(struct ggml_tensor *a, int32_t n_kv_max)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_flash_attn_ext_add_sinks</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a876d9b1168ce1a9b5b0ab6ccb39d5ef6</anchor>
      <arglist>(struct ggml_tensor *a, struct ggml_tensor *sinks)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_flash_attn_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab4d1c3355d059a09e6c19d13cf89f525</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *q, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *d, bool masked)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_ssm_conv</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9ca19d6817c754b4b7cbda5843efa284</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *sx, struct ggml_tensor *c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_ssm_scan</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a872bcc5e5c79be0fd3c9a6b876c009ff</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *s, struct ggml_tensor *x, struct ggml_tensor *dt, struct ggml_tensor *A, struct ggml_tensor *B, struct ggml_tensor *C, struct ggml_tensor *ids, int64_t K)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_win_part</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4f5216b8d64b0e7060e7bdcf1c1261fa</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int w)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_win_unpart</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2c1395022180c5840e81aec8bb89f3be</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int w0, int h0, int w)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_unary</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acd2fe19a6732fc5d8473c55177444042</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_unary_op op)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_unary_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa97977cee79c65aecee5de4390699274</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, enum ggml_unary_op op)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_get_rel_pos</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab8fc95daf8787ee3540e413d159d155c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, int qh, int kh)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add_rel_pos</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a715047341fed114d50ae90dee2e8bc0c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *pw, struct ggml_tensor *ph)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_add_rel_pos_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af0fe13d7905a74a5c0ab5432a61366d8</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *pw, struct ggml_tensor *ph)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rwkv_wkv6</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad37490d64a1a0a7c403b46fa85809f2a</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *r, struct ggml_tensor *tf, struct ggml_tensor *td, struct ggml_tensor *state)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gated_linear_attn</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a43359b9061f5902b6de72b78d3613cea</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *q, struct ggml_tensor *g, struct ggml_tensor *state, float scale)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_rwkv_wkv7</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a3c68d5e26a0dd416c7b08cf41463b6fe</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *r, struct ggml_tensor *w, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *state)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_solve_tri</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a494ef7c50749508271eb8eeee79182d1</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, bool left, bool lower, bool uni)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_gated_delta_net</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a8afe1173957fe6308fe2093d59dc16ee</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *q, struct ggml_tensor *k, struct ggml_tensor *v, struct ggml_tensor *g, struct ggml_tensor *beta, struct ggml_tensor *state, int64_t K)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_lightning_indexer</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>add005bb2368eeac070a5b0d8e6f424f6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *q, struct ggml_tensor *k, struct ggml_tensor *weights, struct ggml_tensor *mask)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dsv4_hc_comb</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aea727ff8862f0b00726a8cbd0c9b8f2c</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *mixes, struct ggml_tensor *scale, struct ggml_tensor *base, float eps, int32_t n_iter)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dsv4_hc_pre</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5e7dc2c9fef2fffd6d7dbf67083e8dcc</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *x, struct ggml_tensor *weights)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dsv4_hc_pre_gated</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a10317c15ca71f0331f6fda03fd017419</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *x, struct ggml_tensor *gate, float scale)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_dsv4_hc_post</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a66c00492e28c99bba5cb159ec64abe9b</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *x, struct ggml_tensor *residual, struct ggml_tensor *post, struct ggml_tensor *comb)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_top_k_mask</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aeb3e3b4d78b17e6239a180464361b716</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *mask, struct ggml_tensor *top_k, struct ggml_tensor *score, struct ggml_tensor *blocks, struct ggml_tensor *extra)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom1</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acc2fa7f88e08814d6354197e74db5564</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, ggml_custom1_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom1_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aee50ac9c46c0d28bd242b3eb674feed6</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, ggml_custom1_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom2</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abfa813de549c265ee4847f3f566c2882</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, ggml_custom2_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom2_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acbaf89691aff09b81b3f9e09986b5446</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, ggml_custom2_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom3</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af617e9b19bbfc015ed231802c4ea0b4f</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, ggml_custom3_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_map_custom3_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a815b411a016c9fcebf1f3dc44442b21d</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c, ggml_custom3_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_custom_4d</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aeaaf495627b23ff21b4e96a9645026bb</anchor>
      <arglist>(struct ggml_context *ctx, enum ggml_type type, int64_t ne0, int64_t ne1, int64_t ne2, int64_t ne3, struct ggml_tensor **args, int n_args, ggml_custom_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_custom_inplace</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aaf154ce6b4ac52efedab751cb2859b32</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor **args, int n_args, ggml_custom_op_t fun, int n_tasks, void *userdata)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cross_entropy_loss</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a7a3a7297e4700813b842b5cbd6397b8e</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_cross_entropy_loss_back</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a32968ff674e5543063c4f6f18df6d2eb</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *b, struct ggml_tensor *c)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_opt_step_adamw</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a819df94c6bf4085c6963a853cc9dbe59</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *grad, struct ggml_tensor *m, struct ggml_tensor *v, struct ggml_tensor *adamw_params)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_opt_step_sgd</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a713c060848c6dab98fadc55785881b04</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_tensor *a, struct ggml_tensor *grad, struct ggml_tensor *sgd_params)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_build_forward_select</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a34a560a3e0385abfc67c1250a1727c32</anchor>
      <arglist>(struct ggml_cgraph *cgraph, struct ggml_tensor **tensors, int n_tensors, int idx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_build_forward_expand</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af301bb1c9dac4be086c952f7875b9d43</anchor>
      <arglist>(struct ggml_cgraph *cgraph, struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_build_forward_order</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a230f71879c7e17d8447ac5a86fd8d8cf</anchor>
      <arglist>(struct ggml_cgraph *cgraph, struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_build_backward_expand</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adaa0b0da2f52f6fd84ea9e14d3a3d663</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_cgraph *cgraph, struct ggml_tensor **grad_accs)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_cgraph *</type>
      <name>ggml_new_graph</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ae8193892ec6f57159a8dbfb22ecc58ef</anchor>
      <arglist>(struct ggml_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_cgraph *</type>
      <name>ggml_new_graph_custom</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a1924f3519040166915afb1bc37b68c48</anchor>
      <arglist>(struct ggml_context *ctx, size_t size, bool grads)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_cgraph *</type>
      <name>ggml_graph_dup</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a50fb08832a14d6e8b68680f1c6c19eb5</anchor>
      <arglist>(struct ggml_context *ctx, struct ggml_cgraph *cgraph, bool force_grads)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_cpy</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acec6032839b491250755abc7ef00fe19</anchor>
      <arglist>(struct ggml_cgraph *src, struct ggml_cgraph *dst)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_reset</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afa2e8c09d89d29b2da492d25c32b0ba5</anchor>
      <arglist>(struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_clear</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a98fe35ab43fa3c8b07eade3fc41bab19</anchor>
      <arglist>(struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_graph_size</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5abb37eb3bba6bfa850a23643bca2657</anchor>
      <arglist>(struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_graph_node</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4afe581eeabd58dc738b477c2564f400</anchor>
      <arglist>(struct ggml_cgraph *cgraph, int i)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor **</type>
      <name>ggml_graph_nodes</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a5f17b91c2218512acbb5650526ce88c6</anchor>
      <arglist>(struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>ggml_graph_n_nodes</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a2780ea9765680cff275b218104dd82da</anchor>
      <arglist>(struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_add_node</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a4bff96354be1edf8d501bff4a369e782</anchor>
      <arglist>(struct ggml_cgraph *cgraph, struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_graph_overhead</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a9cce68da6760745c03d7bd210cf870fc</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_graph_overhead_custom</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab155aadb4b552d927c049cb4d0c96ae7</anchor>
      <arglist>(size_t size, bool grads)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_graph_get_tensor</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a705911fe4388af0b3828ce6cf9833f2c</anchor>
      <arglist>(const struct ggml_cgraph *cgraph, const char *name)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_graph_get_grad</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>affbdd3fbe8efb8bc46f860a13a82c3a5</anchor>
      <arglist>(const struct ggml_cgraph *cgraph, const struct ggml_tensor *node)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_graph_get_grad_acc</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>afd85b8124264e07fe60bc7a548374e07</anchor>
      <arglist>(const struct ggml_cgraph *cgraph, const struct ggml_tensor *node)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_print</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a50475a70b9be824aaa15d5f517180e12</anchor>
      <arglist>(const struct ggml_cgraph *cgraph)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_graph_dump_dot</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>abdf13ff05e00cd179925f4b3f5028b4f</anchor>
      <arglist>(const struct ggml_cgraph *gb, const struct ggml_cgraph *cgraph, const char *filename)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_log_get</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a23122a25faa51abf996ea7779bc11ce4</anchor>
      <arglist>(ggml_log_callback *log_callback, void **user_data)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_log_set</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a85e91f3ad64f7dd0f416c72fe50fb31d</anchor>
      <arglist>(ggml_log_callback log_callback, void *user_data)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_tensor *</type>
      <name>ggml_set_zero</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>adccc3a44b740668cdc73d7f52daf7fe0</anchor>
      <arglist>(struct ggml_tensor *tensor)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_quantize_init</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af60c69c27c4d1b93ed0011e0cfdefb9a</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_quantize_free</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>acb1d01d5b3bfab058717a5ca68911c01</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_quantize_requires_imatrix</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a0261847a03414526675912608df4f400</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>size_t</type>
      <name>ggml_quantize_chunk</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a35a7a8c5dd0910df80474b6071b17c5d</anchor>
      <arglist>(enum ggml_type type, const float *src, void *dst, int64_t start, int64_t nrows, int64_t n_per_row, const float *imatrix)</arglist>
    </member>
    <member kind="function">
      <type>const struct ggml_type_traits *</type>
      <name>ggml_get_type_traits</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aa65e559cd42ece5356a9c95fc3d8ff7a</anchor>
      <arglist>(enum ggml_type type)</arglist>
    </member>
    <member kind="function">
      <type>struct ggml_threadpool_params</type>
      <name>ggml_threadpool_params_default</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>a869adf548233b79d23f7e92eda61df5c</anchor>
      <arglist>(int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>ggml_threadpool_params_init</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ad85af947c636551d74c821bdddcf0adb</anchor>
      <arglist>(struct ggml_threadpool_params *p, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>ggml_threadpool_params_match</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>ab39378ae6e2544ee9ce330b8f63ea5ec</anchor>
      <arglist>(const struct ggml_threadpool_params *p0, const struct ggml_threadpool_params *p1)</arglist>
    </member>
    <member kind="variable">
      <type>GGML_NORETURN int</type>
      <name>line</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>aba8eb0a0a95feae5a08911942ee89c58</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>GGML_NORETURN int const char *</type>
      <name>fmt</name>
      <anchorfile>ggml_8h.html</anchorfile>
      <anchor>af240fc67053631eb121f603ab7f70394</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="file">
    <name>whisper.h</name>
    <path></path>
    <filename>whisper_8h.html</filename>
    <includes id="ggml_8h" name="ggml.h" local="yes" import="no" module="no" objc="no">ggml.h</includes>
    <class kind="struct">whisper_ahead</class>
    <class kind="struct">whisper_aheads</class>
    <class kind="struct">whisper_context_params</class>
    <class kind="struct">whisper_token_data</class>
    <class kind="struct">whisper_model_loader</class>
    <class kind="struct">whisper_grammar_element</class>
    <class kind="struct">whisper_vad_params</class>
    <class kind="struct">whisper_timings</class>
    <class kind="struct">whisper_full_params</class>
    <class kind="struct">whisper_vad_context_params</class>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_DEPRECATED</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ada0f516ddcf61846f817733e1e3151c6</anchor>
      <arglist>(func, hint)</arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_API</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a06cf874f196f560c1b9f06014553c9ec</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_SAMPLE_RATE</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a8ed50d51deb3ed41906c8217324de12b</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_N_FFT</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a49ff80188d1b42f1b231118d0b1aaafa</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_HOP_LENGTH</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a1fe2ba45276a5498ddd24f1ff33954d7</anchor>
      <arglist></arglist>
    </member>
    <member kind="define">
      <type>#define</type>
      <name>WHISPER_CHUNK_SIZE</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa48d413e203b1991eafe0baaabe0e61d</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>int32_t</type>
      <name>whisper_pos</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a496daa9aa753b2337b3b5603bd9f3cc2</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>int32_t</type>
      <name>whisper_token</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a3fbd278bbd758c19283e998e789657d5</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>int32_t</type>
      <name>whisper_seq_id</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a606c39bb734211e5cf05e4c255340601</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_ahead</type>
      <name>whisper_ahead</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a57643a3f4414cda0eeccd710b7eb7512</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_aheads</type>
      <name>whisper_aheads</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a385ca33ad1e975ca7c93ddad1a3f615f</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_token_data</type>
      <name>whisper_token_data</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5627f8285a61383970554b7141b1c29a</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_model_loader</type>
      <name>whisper_model_loader</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7830bfd10284e3ce7b5718e93b0ec627</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_grammar_element</type>
      <name>whisper_grammar_element</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a426063c026c1ea894ea9089b0fddcd4d</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>struct whisper_vad_params</type>
      <name>whisper_vad_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>acfac5c1e37e61a6df91e66f698900e73</anchor>
      <arglist></arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>whisper_new_segment_callback</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a1f7814265b289ac0e36ba18958394ac7</anchor>
      <arglist>)(struct whisper_context *ctx, struct whisper_state *state, int n_new, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>whisper_progress_callback</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aea24bc120b0b731c17c1beb2bd0133bc</anchor>
      <arglist>)(struct whisper_context *ctx, struct whisper_state *state, int progress, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>bool(*</type>
      <name>whisper_encoder_begin_callback</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a979c6b7e9a41f0041d7503361df5ff0a</anchor>
      <arglist>)(struct whisper_context *ctx, struct whisper_state *state, void *user_data)</arglist>
    </member>
    <member kind="typedef">
      <type>void(*</type>
      <name>whisper_logits_filter_callback</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a0e9fabd8d5f3afd024a18016dde4b73d</anchor>
      <arglist>)(struct whisper_context *ctx, struct whisper_state *state, const whisper_token_data *tokens, int n_tokens, float *logits, void *user_data)</arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>whisper_alignment_heads_preset</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916c</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_NONE</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916cac8dfbac13bde19325bd964b8fc1e31bf</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_N_TOP_MOST</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916cae4d2b0515da2e461bf7d74e93be0c626</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_CUSTOM</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916cae16f8c8052cb9986b25a9301aaa33b9b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_TINY_EN</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca1b907ac8818380989479a4310e90c24f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_TINY</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916cac81db530bc9e60409ee969e6ed9c0102</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_BASE_EN</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916cae83b675a0605cfb67745a9234f783820</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_BASE</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca5b93432abf28ab2930f1d061d490dabb</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_SMALL_EN</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca949688c215e930ba1ffecae82688fdb5</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_SMALL</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca24d6f9acdf432bf33942b60d3bc16bd1</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_MEDIUM_EN</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916caed5fe91573c252518e7ef66f384d88d1</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_MEDIUM</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca1815f4e87689c8856f5f409eddbb1a6d</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_LARGE_V1</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca43cca337da7052865b44acfef198cb3f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_LARGE_V2</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca99513865421851f1862740e493b0c16a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_LARGE_V3</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca00e557f063e5cdf98800b6d81722aff7</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_AHEADS_LARGE_V3_TURBO</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5c911a44fbe3c2a071e5136eca77916ca2687b2b1e530e5908af853d2400c5006</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>whisper_gretype</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_END</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aadfca9fde280e72881ef7bf84eb30fc31</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_ALT</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aa5201bb6ae6fd280fed2253e8d8c02867</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_RULE_REF</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aa723c9dcb1c9547d3c34a97e0adde9c9f</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_CHAR</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aa0bae7649199244ce50411dbd4e3eb9dd</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_CHAR_NOT</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aae386204a44cdfa9948c73caaf2b5fd38</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_CHAR_RNG_UPPER</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aa5603bad184515b54a9037bdbf6e3089a</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_GRETYPE_CHAR_ALT</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec621a258343831124f35b6e21ec0f7aaa847386ade80992c2ae530d8a1dc41d4</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumeration">
      <type></type>
      <name>whisper_sampling_strategy</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa228dc9aa5df8281b2448e661428580b</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_SAMPLING_GREEDY</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa228dc9aa5df8281b2448e661428580ba94fac01686f2658837f51cd66d73bb61</anchor>
      <arglist></arglist>
    </member>
    <member kind="enumvalue">
      <name>WHISPER_SAMPLING_BEAM_SEARCH</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa228dc9aa5df8281b2448e661428580ba16e93798ebd8ac30c2c3b68c03d1c403</anchor>
      <arglist></arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_version</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac457efb9a1b5782228505fd8c14dc821</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_file_with_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae3289e11435d24b50b0d443a19ea1396</anchor>
      <arglist>(const char *path_model, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_buffer_with_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6771658904f1e97cdd2d26602237d7ec</anchor>
      <arglist>(void *buffer, size_t buffer_size, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_with_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a943edb6790d3b3bda411af7cde188a82</anchor>
      <arglist>(struct whisper_model_loader *loader, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_file_with_params_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6562af290b07ae132b38136f9be48f84</anchor>
      <arglist>(const char *path_model, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_buffer_with_params_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a63ed7fc4c17a4c096f43ce8d6fdd3f69</anchor>
      <arglist>(void *buffer, size_t buffer_size, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_with_params_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>afc2738f720a409749854c1e3914d909f</anchor>
      <arglist>(struct whisper_model_loader *loader, struct whisper_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_file</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa348abcc62d8e7b2f4333b3316f5d263</anchor>
      <arglist>(const char *path_model)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_buffer</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac416afbd4a6171dbdb34c2a6716da77e</anchor>
      <arglist>(void *buffer, size_t buffer_size)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7f6673cdc5fe22181b6eb13904e90598</anchor>
      <arglist>(struct whisper_model_loader *loader)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_file_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad8809cb6c8515aa1b386c530bbf561b3</anchor>
      <arglist>(const char *path_model)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_from_buffer_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a13a7af47748a01d6a732615e0b99590a</anchor>
      <arglist>(void *buffer, size_t buffer_size)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context *</type>
      <name>whisper_init_no_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a662a0ae91c5f3d750f6e7c7edb5ed4e9</anchor>
      <arglist>(struct whisper_model_loader *loader)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_state *</type>
      <name>whisper_init_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a3182a56466c770e721ce23e528d7c306</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_ctx_init_openvino_encoder_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a0f2e1423f989d31c1a64712b20e44936</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, const char *model_path, const char *device, const char *cache_dir)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_ctx_init_openvino_encoder</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac377d31c6e3db8c59e4cc436bebc5ba0</anchor>
      <arglist>(struct whisper_context *ctx, const char *model_path, const char *device, const char *cache_dir)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_free</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae87bee81792b8aaf8a50aa89bfde58c6</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_free_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a68cb5e56aafd7c76cd4ef058a9f596bb</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_free_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac468f59707ffe43c9500170f7a941ea3</anchor>
      <arglist>(struct whisper_full_params *params)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_free_context_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a54d5fcb7d306d9c50c737948159bda1f</anchor>
      <arglist>(struct whisper_context_params *params)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_pcm_to_mel</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa42e505353936aba17b36a315f6b54f5</anchor>
      <arglist>(struct whisper_context *ctx, const float *samples, int n_samples, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_pcm_to_mel_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae9e6bc6f63a992c3660a852f62099b04</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, const float *samples, int n_samples, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_set_mel</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae40eee9eb42e83595a38dca99202e652</anchor>
      <arglist>(struct whisper_context *ctx, const float *data, int n_len, int n_mel)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_set_mel_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5391ccda888cec2d516bd7961ace4d6b</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, const float *data, int n_len, int n_mel)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_encode</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>afc15856ad7f87c7add42f5784f37cdd9</anchor>
      <arglist>(struct whisper_context *ctx, int offset, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_encode_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae9becc17cb962b527f2780139d7fb381</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, int offset, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_decode</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a769e1b85aecc8274acd6a9363d269236</anchor>
      <arglist>(struct whisper_context *ctx, const whisper_token *tokens, int n_tokens, int n_past, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_decode_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ab43583b2893c36370c213c91126a9f74</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, const whisper_token *tokens, int n_tokens, int n_past, int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_tokenize</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a0566a7d56da5ffcca7a356fabb514813</anchor>
      <arglist>(struct whisper_context *ctx, const char *text, whisper_token *tokens, int n_max_tokens)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_token_count</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a4308e4d01fdf0c45c030b7f38e2b9136</anchor>
      <arglist>(struct whisper_context *ctx, const char *text)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_lang_max_id</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6cec76fe71533af36777f2cdbac826f7</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_lang_id</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa21c3b730be15a84bb1794e099162744</anchor>
      <arglist>(const char *lang)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_lang_str</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aae0635b174a9477f6be673785d271912</anchor>
      <arglist>(int id)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_lang_str_full</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a041c9fab8a15554a5fe18c7ed19fd6b7</anchor>
      <arglist>(int id)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_lang_auto_detect</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad8f1afe56e3bb85a150f294b0cfe2d6f</anchor>
      <arglist>(struct whisper_context *ctx, int offset_ms, int n_threads, float *lang_probs)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_lang_auto_detect_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aec182fdc85aca5d79f47e6849db43b93</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, int offset_ms, int n_threads, float *lang_probs)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_n_len</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aea5112d32d1dbbb68dbab2cd91cdc646</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_n_len_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6e7070bf30d5af2c9ee60727117d0852</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_n_vocab</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa4b154b514bd70fff1fae56cea17fee7</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_n_text_ctx</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a34ef0416f63c65f32b615bf279eb9037</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_n_audio_ctx</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>af261780887960e7320eb2e3a167d6260</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_is_multilingual</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa9f2ad701783c6dac87477b39fa0d0fb</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_vocab</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac2e0c5e8a14c713e233b0b526a47312c</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_audio_ctx</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a1030447d4ed595eec2c7b0e814af99f4</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_audio_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a373d21222186394c0f77d53ccc90677b</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_audio_head</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6dce328bd4e69753fa63fb410ab6999e</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_audio_layer</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a037f2712e574701c2c8f14514907ac91</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_text_ctx</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9cef044e576785431b583fa12e1c8a72</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_text_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a2edf003692daadeb14e1dc1765874bf8</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_text_head</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a27450627a7b841e023aa9c1994a842e3</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_text_layer</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a47356324f52d23ee927c5e237af1afad</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_n_mels</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a8fb1b52f78863e494a97ca037849d7ea</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_ftype</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a21bd453593fa13cca1fbf53886161543</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_model_type</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a4f55a2b6e7ca86b3e0d823edebc01eb6</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>float *</type>
      <name>whisper_get_logits</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a76a2a3e9ed6dec4ba1d1b1bcb7bc5977</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>float *</type>
      <name>whisper_get_logits_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a294fe4046d04457e25acc25c0158edff</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_token_to_str</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae1c66b1c3d9d555a30e59726447c5eba</anchor>
      <arglist>(struct whisper_context *ctx, whisper_token token)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_model_type_readable</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa364908f99cf564d5ac8d38011fd0e7c</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_eot</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a0b8985132cb6d2f916af6d09fb36828e</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_sot</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aedc77184ce7e248af9c540c04fa25131</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_solm</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>af5616924c27605950fad662fd662d732</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_prev</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aaaac7ced14c6ee85715c122336d77d80</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_nosp</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ae6cd7d4447571678af96782a92c32356</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_not</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aff554cced4257a2d4190068a886f2fe1</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_beg</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a786ccca1eb7ba3b94623d9e38339e668</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_lang</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ade10ad7ca6b27d119a2a30115ea3c62f</anchor>
      <arglist>(struct whisper_context *ctx, int lang_id)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_translate</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9cf6c0350c9521731b5988b3974b101b</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_token_transcribe</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a4640031e77cf46f910226069810c0bf5</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_timings *</type>
      <name>whisper_get_timings</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a247fcf070d029785c81556ff05ffa272</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_print_timings</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9ddaf60a65c738940cd421bb0e93795c</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_reset_timings</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>abab5e27692e7ec85d083d92565595319</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_print_system_info</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ab9fe91ac6ef1c4213c63f37d9c259dac</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context_params *</type>
      <name>whisper_context_default_params_by_ref</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a4aed717169c10fc79f40160d7d9317cb</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_context_params</type>
      <name>whisper_context_default_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9275c735ba9b1f91290430710ff760ec</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_full_params *</type>
      <name>whisper_full_default_params_by_ref</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a09305c6264c1ecfc672cba2b402ac765</anchor>
      <arglist>(enum whisper_sampling_strategy strategy)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_full_params</type>
      <name>whisper_full_default_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a0e90a7757be4e9ab5c90d31790911535</anchor>
      <arglist>(enum whisper_sampling_strategy strategy)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6ab3cb6a4403521a14e0f3d0bfd1aefe</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_full_params params, const float *samples, int n_samples)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_with_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7d3b2f20c06d15cc425c30284df75f94</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, struct whisper_full_params params, const float *samples, int n_samples)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_parallel</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad17c28f174036e5dab927bca9140e706</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_full_params params, const float *samples, int n_samples, int n_processors)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_segments</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aedb66cf67f24ab00e143a12d4504f801</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_segments_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ab302ca99f8d8289c0236658337a616c5</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_lang_id</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a49f6ab7a825417ca8ce01cb730da0d93</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_lang_id_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7b64c57b6e45944e748d93fd3be00e1e</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_segment_t0</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a58163a5c3b173707ffe71195fbd59886</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_segment_t0_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a04ad3f3577f0e6477f069acc95f0b20e</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_segment_t1</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a681837dc03155373c9f73b21b07d2695</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_segment_t1_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a614ec89ce9a201cd4ce8ae12168ce727</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>whisper_full_get_segment_speaker_turn_next</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7edc62db756f9f9d92444616c7400e6a</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>whisper_full_get_segment_speaker_turn_next_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a2d6ce0e23090964a28940ffbce19fee2</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_full_get_segment_text</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a5874b13d062f6c1e893788ca8fb12e5d</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_full_get_segment_text_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aed72851ae7927f1f3b35148628d761e8</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_tokens</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7389b6503b909e75c3f59ff28869cbb4</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_tokens_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9fad289b967a255ab3b9a77fd9003f72</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_full_get_token_text</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6317ccbe15ae5220a9affc486db7741d</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_full_get_token_text_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9fdb142a97c85560e039d134e8e29d5f</anchor>
      <arglist>(struct whisper_context *ctx, struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_full_get_token_id</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a8550c8bb2546208547a27eced4767193</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token</type>
      <name>whisper_full_get_token_id_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a69202d12804d17ee80209370d6c5d6be</anchor>
      <arglist>(struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token_data</type>
      <name>whisper_full_get_token_data</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>aa70050d45a40328e655d68963c5bd1be</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>whisper_token_data</type>
      <name>whisper_full_get_token_data_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a1bdb4f511351355345abd8e08f4fb1ea</anchor>
      <arglist>(struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_token_t0</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a9eed0724783b5ee41ba4b5701fc56266</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_token_t0_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>afda5361653ad5244ed6b8a07f6d052e9</anchor>
      <arglist>(struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_token_t1</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a4962096b059c43bd2a877c23e049fff5</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_token_t1_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a08d22679079b9b0523ba2003881b98ce</anchor>
      <arglist>(struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_full_get_token_p</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>af3024acae28e22883f810ef2a2f1cf4b</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_full_get_token_p_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7ab6c739aaaf6f3fcaf72cbfc69be10c</anchor>
      <arglist>(struct whisper_state *state, int i_segment, int i_token)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_vad_segments</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a537005c710f8f97def3f39ce68347ca4</anchor>
      <arglist>(struct whisper_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_full_n_vad_segments_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a78640f8f5a65a47aa5b36d420fbd6c8b</anchor>
      <arglist>(struct whisper_state *state)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_vad_segment_t0</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a2285ea4c5d84672a827e8b8ca10ba052</anchor>
      <arglist>(struct whisper_context *ctx, int i)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_vad_segment_t0_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a996618ff789bc8b89fffbcea5faec32d</anchor>
      <arglist>(struct whisper_state *state, int i)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_vad_segment_t1</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a2ebdc36dfa47a84a63db303bd190aa5a</anchor>
      <arglist>(struct whisper_context *ctx, int i)</arglist>
    </member>
    <member kind="function">
      <type>int64_t</type>
      <name>whisper_full_get_vad_segment_t1_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6c65107543b19bbdd1b5f4bf28c4c8f4</anchor>
      <arglist>(struct whisper_state *state, int i)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_params</type>
      <name>whisper_vad_default_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a297720578eb9b92649f94f1b366ce65d</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_context_params</type>
      <name>whisper_vad_default_context_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a546544ae9152b6ad7ada64fb8a1fe206</anchor>
      <arglist>(void)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_context *</type>
      <name>whisper_vad_init_from_file_with_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a661ef7f82862b12fa3e3d52b06942544</anchor>
      <arglist>(const char *path_model, struct whisper_vad_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_context *</type>
      <name>whisper_vad_init_with_params</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a532ff352991260b617de18f059505fe3</anchor>
      <arglist>(struct whisper_model_loader *loader, struct whisper_vad_context_params params)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>whisper_vad_detect_speech</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a26d35ae47a3e7e0594c2861baaf33f4c</anchor>
      <arglist>(struct whisper_vad_context *vctx, const float *samples, int n_samples)</arglist>
    </member>
    <member kind="function">
      <type>bool</type>
      <name>whisper_vad_detect_speech_no_reset</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a074285cf1931e77630f41cfe8735a3ed</anchor>
      <arglist>(struct whisper_vad_context *vctx, const float *samples, int n_samples)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_vad_reset_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac0560ffb9b8163d2e464c70f71dc926d</anchor>
      <arglist>(struct whisper_vad_context *vctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_vad_n_probs</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a3b2e41d49f20cc162db08ea59d10b957</anchor>
      <arglist>(struct whisper_vad_context *vctx)</arglist>
    </member>
    <member kind="function">
      <type>float *</type>
      <name>whisper_vad_probs</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a8c974cee62cb118c81939bd00afd766d</anchor>
      <arglist>(struct whisper_vad_context *vctx)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_segments *</type>
      <name>whisper_vad_segments_from_probs</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a95b0dc58a4fcc03bc5ec6dc98fca30fa</anchor>
      <arglist>(struct whisper_vad_context *vctx, struct whisper_vad_params params)</arglist>
    </member>
    <member kind="function">
      <type>struct whisper_vad_segments *</type>
      <name>whisper_vad_segments_from_samples</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac6610e8835034195cf642da7fcced5c5</anchor>
      <arglist>(struct whisper_vad_context *vctx, struct whisper_vad_params params, const float *samples, int n_samples)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_vad_segments_n_segments</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad93819ee481b196c2278044dbaa09dd0</anchor>
      <arglist>(struct whisper_vad_segments *segments)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_vad_segments_get_segment_t0</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a81fbb0fd925a43baf5b05b94fbd43ecb</anchor>
      <arglist>(struct whisper_vad_segments *segments, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_vad_segments_get_segment_t1</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a520c00e234562062299e6e914aa32b71</anchor>
      <arglist>(struct whisper_vad_segments *segments, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_vad_free_segments</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a7d37d19fbac0ef6cba0d4f89cd598fc9</anchor>
      <arglist>(struct whisper_vad_segments *segments)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_vad_free</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad3ebd4358f43fdc813f8abc26e1f0e7f</anchor>
      <arglist>(struct whisper_vad_context *ctx)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_bench_memcpy</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ad44fb05e7528e7846af333d906dc0794</anchor>
      <arglist>(int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_bench_memcpy_str</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>af2a41b3838e1af7ce3a50b7f2af2a0cb</anchor>
      <arglist>(int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>int</type>
      <name>whisper_bench_ggml_mul_mat</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a02faf88fa62ca929edc8952b30d28f56</anchor>
      <arglist>(int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>const char *</type>
      <name>whisper_bench_ggml_mul_mat_str</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>ac69eff615c133e70c91412fd035793a0</anchor>
      <arglist>(int n_threads)</arglist>
    </member>
    <member kind="function">
      <type>void</type>
      <name>whisper_log_set</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>af66b8ba5dd171a89b0d51e013aa73da9</anchor>
      <arglist>(ggml_log_callback log_callback, void *user_data)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_full_get_segment_no_speech_prob</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6f2c5649911f22731b48abfc58cc33ba</anchor>
      <arglist>(struct whisper_context *ctx, int i_segment)</arglist>
    </member>
    <member kind="function">
      <type>float</type>
      <name>whisper_full_get_segment_no_speech_prob_from_state</name>
      <anchorfile>whisper_8h.html</anchorfile>
      <anchor>a6d6e5bb59574afe09059d7fb6c076e5f</anchor>
      <arglist>(struct whisper_state *state, int i_segment)</arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_backend_dev_caps</name>
    <filename>structggml__backend__dev__caps.html</filename>
    <member kind="variable">
      <type>bool</type>
      <name>async</name>
      <anchorfile>structggml__backend__dev__caps.html</anchorfile>
      <anchor>a575d9308d15924ed3216dbfe941ef1a9</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>host_buffer</name>
      <anchorfile>structggml__backend__dev__caps.html</anchorfile>
      <anchor>aafd75df6dc03e297236cefaddf21cad0</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>buffer_from_host_ptr</name>
      <anchorfile>structggml__backend__dev__caps.html</anchorfile>
      <anchor>a2bd08c08aa68ca1789852e6bd95987f2</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>events</name>
      <anchorfile>structggml__backend__dev__caps.html</anchorfile>
      <anchor>aab93b3cb0b12b139be02f72610e0d6d1</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>mmap_support</name>
      <anchorfile>structggml__backend__dev__caps.html</anchorfile>
      <anchor>ac7b3a6d2b224d23890842ec97ad52e5c</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_backend_dev_props</name>
    <filename>structggml__backend__dev__props.html</filename>
    <member kind="variable">
      <type>const char *</type>
      <name>name</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>a755cb8b60c7818d6ddbe27a481905e14</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>description</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>a6d4121dc705c808073d9e5538c88c6d9</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>memory_free</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>aa54e0b03ffe15a225d57fad442b04962</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>memory_total</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>a66acd51be4e8e5145110daa1a6ab610e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>enum ggml_backend_dev_type</type>
      <name>type</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>a0c70acfa68fd4300661eee991dbe838f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>device_id</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>a7c36f4374155b82323c8e78212e20a46</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_backend_dev_caps</type>
      <name>caps</name>
      <anchorfile>structggml__backend__dev__props.html</anchorfile>
      <anchor>ad3f94188fe70ea864f7c9e7ea564a761</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_backend_feature</name>
    <filename>structggml__backend__feature.html</filename>
    <member kind="variable">
      <type>const char *</type>
      <name>name</name>
      <anchorfile>structggml__backend__feature.html</anchorfile>
      <anchor>a6f8eff6512d21bdf5be8c4c2412f8e22</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>value</name>
      <anchorfile>structggml__backend__feature.html</anchorfile>
      <anchor>a301ef49a1298dcab2ade867ce95225c8</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_backend_graph_copy</name>
    <filename>structggml__backend__graph__copy.html</filename>
    <member kind="variable">
      <type>ggml_backend_buffer_t</type>
      <name>buffer</name>
      <anchorfile>structggml__backend__graph__copy.html</anchorfile>
      <anchor>a5f145005481cf2608eb8a2676b772256</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_context *</type>
      <name>ctx_allocated</name>
      <anchorfile>structggml__backend__graph__copy.html</anchorfile>
      <anchor>a73553abc4c87185f0f29760efc4054bd</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_context *</type>
      <name>ctx_unallocated</name>
      <anchorfile>structggml__backend__graph__copy.html</anchorfile>
      <anchor>a379c9a4dad9e8b785004c47d29f096ea</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_cgraph *</type>
      <name>graph</name>
      <anchorfile>structggml__backend__graph__copy.html</anchorfile>
      <anchor>a0e6b2c3c2e16056c4300fe0795ef295f</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_backend_meta_split_state</name>
    <filename>structggml__backend__meta__split__state.html</filename>
    <member kind="variable">
      <type>enum ggml_backend_meta_split_axis</type>
      <name>axis</name>
      <anchorfile>structggml__backend__meta__split__state.html</anchorfile>
      <anchor>aabda25488135bc3595f160c83e84dbc4</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>ne</name>
      <anchorfile>structggml__backend__meta__split__state.html</anchorfile>
      <anchor>ade3c278a5e8a702e367e1453873b7f13</anchor>
      <arglist>[16 *GGML_BACKEND_META_MAX_DEVICES]</arglist>
    </member>
    <member kind="variable">
      <type>uint32_t</type>
      <name>nr</name>
      <anchorfile>structggml__backend__meta__split__state.html</anchorfile>
      <anchor>a1a9a5a2fd235a9cc163a94779619cbf4</anchor>
      <arglist>[16]</arglist>
    </member>
    <member kind="variable">
      <type>uint32_t</type>
      <name>n_segments</name>
      <anchorfile>structggml__backend__meta__split__state.html</anchorfile>
      <anchor>a8725f2245e15cd5dbd7d6e715c48f3b5</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_bf16_t</name>
    <filename>structggml__bf16__t.html</filename>
    <member kind="variable">
      <type>uint16_t</type>
      <name>bits</name>
      <anchorfile>structggml__bf16__t.html</anchorfile>
      <anchor>a356a11b7e83a1c9b403e38d980f8e763</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_fp8_e4m3_t</name>
    <filename>structggml__fp8__e4m3__t.html</filename>
    <member kind="variable">
      <type>uint8_t</type>
      <name>bits</name>
      <anchorfile>structggml__fp8__e4m3__t.html</anchorfile>
      <anchor>a4dacd402e17d99cb42cdfe3807de34de</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_init_params</name>
    <filename>structggml__init__params.html</filename>
    <member kind="variable">
      <type>size_t</type>
      <name>mem_size</name>
      <anchorfile>structggml__init__params.html</anchorfile>
      <anchor>a5ede508e399874a98eeca731d71a7e0b</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>mem_buffer</name>
      <anchorfile>structggml__init__params.html</anchorfile>
      <anchor>abe8bc32cccaebad17a238bd3055eac68</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>no_alloc</name>
      <anchorfile>structggml__init__params.html</anchorfile>
      <anchor>a5b4bf877ba8af2df9bb60e82d7c1cf01</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_tensor</name>
    <filename>structggml__tensor.html</filename>
    <member kind="variable">
      <type>enum ggml_type</type>
      <name>type</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a7930534d2c0d76949dfce3a87f01cfe9</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_backend_buffer *</type>
      <name>buffer</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a6e2cb37fb08562f56dabd5be1e52329c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>ne</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a424d46f8475a130abee0e22bf776045c</anchor>
      <arglist>[GGML_MAX_DIMS]</arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>nb</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a3c5716e4f971646b6f2fc743340038e3</anchor>
      <arglist>[GGML_MAX_DIMS]</arglist>
    </member>
    <member kind="variable">
      <type>enum ggml_op</type>
      <name>op</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a27100be5974e3bebfef890060c1cd648</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int32_t</type>
      <name>op_params</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a7355ca14603b56d4490c52d72b7fe694</anchor>
      <arglist>[GGML_MAX_OP_PARAMS/sizeof(int32_t)]</arglist>
    </member>
    <member kind="variable">
      <type>int32_t</type>
      <name>flags</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a8a7eb4fcf278b398ba5392f7e53a0da1</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_tensor *</type>
      <name>src</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>ad5c03ad9de0719a778673f1f4cbe986b</anchor>
      <arglist>[GGML_MAX_SRC]</arglist>
    </member>
    <member kind="variable">
      <type>struct ggml_tensor *</type>
      <name>view_src</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a23fdd42718655415ddab6cefb1fe815e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>view_offs</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a35817f6265bb28b9f6b23e9673e8934e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>data</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a2f0993a6dafaa4cbade71ad3a2d07645</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>char</type>
      <name>name</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a0aad729f1d19744dfb5b8818671468ac</anchor>
      <arglist>[GGML_MAX_NAME]</arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>extra</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>a4fa39746af9413d0151b74907020f6ef</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>char</type>
      <name>padding</name>
      <anchorfile>structggml__tensor.html</anchorfile>
      <anchor>aa3cb8212ca646f123ac47794008ed99e</anchor>
      <arglist>[8]</arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_threadpool_params</name>
    <filename>structggml__threadpool__params.html</filename>
    <member kind="variable">
      <type>bool</type>
      <name>cpumask</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>a7df04a4dc75dfff69ed86f516ef58c36</anchor>
      <arglist>[GGML_MAX_N_THREADS]</arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>n_threads</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>a5e45e8b38f0bb33f61e840cbef8ceb3c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>enum ggml_sched_priority</type>
      <name>prio</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>ab7bd8c43d93b32292831581623ec5100</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>uint32_t</type>
      <name>poll</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>a78c1e204ffa3e23c43a9e2ef94f02b96</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>strict_cpu</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>a948587dffaa405f6b207c253dbea3a6f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>paused</name>
      <anchorfile>structggml__threadpool__params.html</anchorfile>
      <anchor>af3021e70f610eeddefcb240a4cb77c1e</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>ggml_type_traits</name>
    <filename>structggml__type__traits.html</filename>
    <member kind="variable">
      <type>const char *</type>
      <name>type_name</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>a73ed08d42379365d89014399d8c9bf35</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>blck_size</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>ad26775ceec704004b02f3a6e99ffc52f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>blck_size_interleave</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>a138504e6f3e58f0362580683eae0aaf6</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>type_size</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>adf73d4321ed45edb68569038b60e1318</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>is_quantized</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>ae462c2cc4525657ecfd84d927ab868c8</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>ggml_to_float_t</type>
      <name>to_float</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>a8cd861de513f793c29431522eca84d89</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>ggml_from_float_t</type>
      <name>from_float_ref</name>
      <anchorfile>structggml__type__traits.html</anchorfile>
      <anchor>a4f577bfa1d326139fbf0275d550a83e3</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_ahead</name>
    <filename>structwhisper__ahead.html</filename>
    <member kind="variable">
      <type>int</type>
      <name>n_text_layer</name>
      <anchorfile>structwhisper__ahead.html</anchorfile>
      <anchor>addf20eb73674f7939b95e2cfd3a83766</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>n_head</name>
      <anchorfile>structwhisper__ahead.html</anchorfile>
      <anchor>a1bc1a620037b9a69b3dfa3dc696660d7</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_aheads</name>
    <filename>structwhisper__aheads.html</filename>
    <member kind="variable">
      <type>size_t</type>
      <name>n_heads</name>
      <anchorfile>structwhisper__aheads.html</anchorfile>
      <anchor>a9d305c1163bcfda6c33f287a101469fe</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const whisper_ahead *</type>
      <name>heads</name>
      <anchorfile>structwhisper__aheads.html</anchorfile>
      <anchor>a74f5dfd935d2b904f83d7f5f1ee7cb86</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_context_params</name>
    <filename>structwhisper__context__params.html</filename>
    <member kind="variable">
      <type>bool</type>
      <name>use_gpu</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>a3e6f4e3fed8a11e4f95cd2a364fed44c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>flash_attn</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>a42c114de4bce5561db8ab26fb1615921</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>gpu_device</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>a99b9ae7c1cdc29d06828e18293661b44</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>dtw_token_timestamps</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>a0c956af7d42d02fbc9922f3675e29e81</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>enum whisper_alignment_heads_preset</type>
      <name>dtw_aheads_preset</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>af234891280c584806f04c66f9876e63e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>dtw_n_top</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>ac9972e9092c92c17ce4ce08c3f2f14fe</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct whisper_aheads</type>
      <name>dtw_aheads</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>a961577f00ae18c0b5ae30a2036a9477f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>dtw_mem_size</name>
      <anchorfile>structwhisper__context__params.html</anchorfile>
      <anchor>ac2c1c14a3cd696f8a47b5b12ba20bd08</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_full_params</name>
    <filename>structwhisper__full__params.html</filename>
    <member kind="variable">
      <type>enum whisper_sampling_strategy</type>
      <name>strategy</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ae97464d6f81952ebdec7c3a49780f245</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>n_threads</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ac36b16491f58eab0c7e8b05a76c5291a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>n_max_text_ctx</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a8ddfaba7e2a71bc60575dac3ac43d03e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>offset_ms</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a3508bee963df20a51ef2be4d4ec93fb1</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>duration_ms</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a90a4f494f9dd9b73e1b4bf29b57ec3a9</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>translate</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>acc0fc6a52c5e73174d81b06150a2a950</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>no_context</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a82cc0e5f76b8d1b9fcf36169fb5f24c5</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>no_timestamps</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ad52d96249d67737fbd39b6b704d10e7a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>single_segment</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a4958b05f60eb4f2b02e6ea5506d61b0b</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>print_special</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aaedfa204cb409384de6dcf4850c9736e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>print_progress</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ae54cb8a55a462abca09645b5a3ca70a0</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>print_realtime</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a023c585b4cf437ccf2242ed494d5bfe1</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>print_timestamps</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a7208f97388af71ab07f382fbdd646ac8</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>token_timestamps</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a6f45caec7e61071ac078aefb8f371e39</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>thold_pt</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aae9abb6b8b117b17baf7a46e5dc72c31</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>thold_ptsum</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>acbc3a06618acd6f0801c7e914e27225a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>max_len</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ad11190e5ab3de49e48b264c6525e4557</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>split_on_word</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a713653cc386d09a02222501d41f785ee</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>max_tokens</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a2f45427d0014ef84932aefdbeba5b4c4</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>debug_mode</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a23c29b66058f1381cbb615281bf2dbdd</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>audio_ctx</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a5a867f574ec07da541afd65dbf6ef83a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>tdrz_enable</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a097450e4343076683d901c28c99bead2</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>suppress_regex</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a158524044fc445e3f0db7e351bad8b3a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>initial_prompt</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a0b93005dd8c3b64f4c496d47d88c14c9</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>carry_initial_prompt</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ade2365e880b3144aa14577dd9538d6e5</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const whisper_token *</type>
      <name>prompt_tokens</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aabc59578578e6880339ce18ed5076bda</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>prompt_n_tokens</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aefc4048d13ff7ba96f928cf06a8668c4</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>language</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a0733115c2f4b12a6ee4ba85355e4ef7e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>detect_language</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aadb63d9bd05921197b420819c7d204fc</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>suppress_blank</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a1641f2b05e20ad74c3098bc86ab32e7d</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>suppress_nst</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>acd5f99cda208a0a46e76e06354248b78</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>temperature</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a025648360f98066b4e02bdc1d1080e9f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>max_initial_ts</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a6228ab566da8b85c682edbd3a9ec217f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>length_penalty</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ab29f146a1e42d02fcb720d7cff297715</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>temperature_inc</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ac79413ee721b23c4eaa992bac01aaed6</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>entropy_thold</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>af3802b976f09b9e843f1508bcf20226b</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>logprob_thold</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a92ba05fb89351b6b84a1e275ad245bc3</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>no_speech_thold</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a235452664c4e0f9b857c21c8634c6410</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>best_of</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a42ada0501d2c0a9f1e6616f8184b4860</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct whisper_full_params::@0</type>
      <name>greedy</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a02c487ce3b7d00082cc6dec7b0e836e8</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>beam_size</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ac3c8bd4793585efaf8445a9ecfd5ee3c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>patience</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aa63db008e9a9c13fd0929877e68fe842</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>struct whisper_full_params::@1</type>
      <name>beam_search</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a0b0888992243fad991b88856bff443e4</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_new_segment_callback</type>
      <name>new_segment_callback</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a9c797ce9724c12781e770e14172ca931</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>new_segment_callback_user_data</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a1a6b5e8a71df640c0bef71ce6a83d07f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_progress_callback</type>
      <name>progress_callback</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aebddf1d1215cfab993395ceff81d37dd</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>progress_callback_user_data</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ad7d0513af6d0f92b0d0117744e748cbb</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_encoder_begin_callback</type>
      <name>encoder_begin_callback</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a994ca1b5cb55a1093ef0db4980699420</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>encoder_begin_callback_user_data</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a1c3aac40224d7287dc64f413924d34ae</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>ggml_abort_callback</type>
      <name>abort_callback</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a17fed8ff32946bcf00260aa28811e523</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>abort_callback_user_data</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aae3cc9a09517e54e9430928587ebd505</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_logits_filter_callback</type>
      <name>logits_filter_callback</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a06c4c2b42974bde9a8bc1502d149d784</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>void *</type>
      <name>logits_filter_callback_user_data</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ab492a8910965db141827b3c91d06a69c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const whisper_grammar_element **</type>
      <name>grammar_rules</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a3141b701fc08261908e83e0a43c030db</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>n_grammar_rules</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>ab5e231453d4ff3d81eef13d13f6b08dc</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t</type>
      <name>i_start_rule</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a0986c259b05f2c00e6fb4711c315ca78</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>grammar_penalty</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>acfad5fc30a1c10ba8265db31f25c4f4a</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>vad</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>aacab7085908a75add05ebcf7f41cbdda</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>const char *</type>
      <name>vad_model_path</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a8bd8849ec4ef978131bdd4a29cdb7201</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_vad_params</type>
      <name>vad_params</name>
      <anchorfile>structwhisper__full__params.html</anchorfile>
      <anchor>a4ef663786a504170f5eaa25d0e61c207</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_grammar_element</name>
    <filename>structwhisper__grammar__element.html</filename>
    <member kind="variable">
      <type>enum whisper_gretype</type>
      <name>type</name>
      <anchorfile>structwhisper__grammar__element.html</anchorfile>
      <anchor>add535d071a7217288e8964fceb48881d</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>uint32_t</type>
      <name>value</name>
      <anchorfile>structwhisper__grammar__element.html</anchorfile>
      <anchor>a7c2f8951497224baa12878b10e491d45</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_model_loader</name>
    <filename>structwhisper__model__loader.html</filename>
    <member kind="variable">
      <type>void *</type>
      <name>context</name>
      <anchorfile>structwhisper__model__loader.html</anchorfile>
      <anchor>ae12bfdb102fab9d27cc2a7a92d097c75</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>size_t(*</type>
      <name>read</name>
      <anchorfile>structwhisper__model__loader.html</anchorfile>
      <anchor>aa981f1e6e8f8ba02d4c5bf797cc12ca9</anchor>
      <arglist>)(void *ctx, void *output, size_t read_size)</arglist>
    </member>
    <member kind="variable">
      <type>bool(*</type>
      <name>eof</name>
      <anchorfile>structwhisper__model__loader.html</anchorfile>
      <anchor>a8e9bcd828eccc38e6098a96d113d4eee</anchor>
      <arglist>)(void *ctx)</arglist>
    </member>
    <member kind="variable">
      <type>void(*</type>
      <name>close</name>
      <anchorfile>structwhisper__model__loader.html</anchorfile>
      <anchor>af2cbb82995f9dee9787434368b8997ee</anchor>
      <arglist>)(void *ctx)</arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_timings</name>
    <filename>structwhisper__timings.html</filename>
    <member kind="variable">
      <type>float</type>
      <name>sample_ms</name>
      <anchorfile>structwhisper__timings.html</anchorfile>
      <anchor>a48393f0ec5a2f79ff59665804baa0fe8</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>encode_ms</name>
      <anchorfile>structwhisper__timings.html</anchorfile>
      <anchor>a1d387565ace8b83d7a2a36b85090ca1b</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>decode_ms</name>
      <anchorfile>structwhisper__timings.html</anchorfile>
      <anchor>ad38481375d22e0ec7515ebad41d76ddb</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>batchd_ms</name>
      <anchorfile>structwhisper__timings.html</anchorfile>
      <anchor>ae1852e19b32d5f9c3bb58b759ebe0a29</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>prompt_ms</name>
      <anchorfile>structwhisper__timings.html</anchorfile>
      <anchor>ae9c977ec61cd8348f7a34371d505d85b</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_token_data</name>
    <filename>structwhisper__token__data.html</filename>
    <member kind="variable">
      <type>whisper_token</type>
      <name>id</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a59e717e7160caea99dfb37031831af46</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>whisper_token</type>
      <name>tid</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a7845b91f05e94e23ebaaf76adf8a0ef5</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>p</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>ac92009576b5fe22d5ee58d78b56b319c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>plog</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a25325e7d89bcb615d33ce45db6ba6f9b</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>pt</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>af4ac85faa3005aa840ec0ab2d2fb13b2</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>ptsum</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>ac0094df8bd89553bb3f261a539a5c016</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>t0</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a96b97efbb1bc8d16f0dfc5cf4399df5e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>t1</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a51e94ca46e55100d4cac6c0e1ec23034</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int64_t</type>
      <name>t_dtw</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>ad4a00daebac2bd3d4954fdc2373f1a8e</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>vlen</name>
      <anchorfile>structwhisper__token__data.html</anchorfile>
      <anchor>a70aa9c9933b8a2a9a73a0a93db0f8621</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_vad_context_params</name>
    <filename>structwhisper__vad__context__params.html</filename>
    <member kind="variable">
      <type>int</type>
      <name>n_threads</name>
      <anchorfile>structwhisper__vad__context__params.html</anchorfile>
      <anchor>a3521e9beaa430ad754f94908411733a6</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>bool</type>
      <name>use_gpu</name>
      <anchorfile>structwhisper__vad__context__params.html</anchorfile>
      <anchor>a61310cf1a60d8ea0bc0569549bfa651f</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>gpu_device</name>
      <anchorfile>structwhisper__vad__context__params.html</anchorfile>
      <anchor>aef54d51816c8b516cbaa5d0b561978df</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="struct">
    <name>whisper_vad_params</name>
    <filename>structwhisper__vad__params.html</filename>
    <member kind="variable">
      <type>float</type>
      <name>threshold</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>abc7e9a3a32bd4e2f26f76b94a4c79c64</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>min_speech_duration_ms</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>a3c47930c55e01248dcd9eb7f73461cfa</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>min_silence_duration_ms</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>ae473ccb7fc7865155174a88706932382</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>max_speech_duration_s</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>ae722e1a869d9bb5bfcee037d4efc4f52</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>int</type>
      <name>speech_pad_ms</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>a80e1518f320ea2d81dcf9a761cd3d12c</anchor>
      <arglist></arglist>
    </member>
    <member kind="variable">
      <type>float</type>
      <name>samples_overlap</name>
      <anchorfile>structwhisper__vad__params.html</anchorfile>
      <anchor>a7d95b512a992aa2e6ed5da81261f6ac7</anchor>
      <arglist></arglist>
    </member>
  </compound>
  <compound kind="page">
    <name>index</name>
    <title>whisper.cpp API</title>
    <filename>index.html</filename>
    <docanchor file="index.html" title="whisper.cpp API">mainpage</docanchor>
  </compound>
</tagfile>

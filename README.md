## 1. Check for an Existing SSH Key

Open the terminal and run:

```jsx
ls -al ~/.ssh
```

Look for these files:

- `id_ed25519` — private key
- `id_ed25519.pub` — public key

If these files already exist, you may be able to use them. Otherwise, generate a new SSH key.

## 2. Generate an SSH Key

Run:

```jsx
ssh-keygen -t ed25519 -C "your_email@example.com"
```

Replace `your_email@example.com` with your GitHub email address.

When prompted:

- Press **Enter** to save the key in the default location.
- Enter a passphrase if you want extra security, or press Enter to leave it empty.

The command creates two files:

- `~/.ssh/id_ed25519` — private key. Never share it.
- `~/.ssh/id_ed25519.pub` — public key. This is the key you add to GitHub.

## 3. Add the Public Key to GitHub

Run:

```jsx
cat ~/.ssh/id_ed25519.pub
```

Copy the entire output, starting with `ssh-ed25519` and ending with your email address.

1. Open GitHub SSH Keys Settings.
2. Click New SSH key.
3. Enter a title, such as `Ubuntu Laptop`.
4. Under Key type, select `Authentication Key`.
5. Paste your public key into the Key field.
6. Click Add SSH key.

Your GitHub account can now recognize your device using its SSH key.

## 4. Test the SSH connection

Run:

```jsx
ssh -T git@github.com
```

The first time you connect, you may see a message asking whether you trust GitHub's host key.

Verify that the displayed fingerprint matches GitHub's published fingerprint, then type `yes` and press `Enter`.

A successful connection displays a message similar to:

```
Hi YOUR_USERNAME! You've successfully authenticated, but GitHub does not provide shell access.
```

This confirms that SSH authentication is working.

## 5.Navigate to your repository

Move into the local repository you want to configure:

```
cd /path/to/your/repository
```

Replace `/path/to/your/repository` with your actual project path.

## 6.Check the current remote URL

Run:

```
git remote-v
```

If the output looks like this:

```
origin  https://github.com/OWNER/REPOSITORY.git (fetch)
origin  https://github.com/OWNER/REPOSITORY.git (push)
```

Your repository is using HTTPS.

If it already looks like `git@github.com:OWNER/REPOSITORY.git`, it is already using SSH, and you can skip Step 7.

## 7. Change the remote URL from HTTPS to SSH

Run the following command, replacing `OWNER` and `REPOSITORY` with the actual GitHub owner and repository name:

```
git remote set-url origingit@github.com:OWNER/REPOSITORY.git
```

then run again:

```
git remote-v
```

The output should now look like this:

```
origin  git@github.com:OWNER/REPOSITORY.git (fetch)
origin  git@github.com:OWNER/REPOSITORY.git (push)
```

Your repository is now configured to use SSH !

now if you want to push your work run:

```
git push
```

If this is your first push and the current branch is not yet connected to a remote tracking branch, run:

```jsx
git push -u origin BRANCH_NAME
```

Replace "BRANCH_NAME" with your current branch name. You can check it using:

```jsx
git branch --show-current
```

The "-u" option sets the upstream branch, so future pushes can usually be done with "git push".

If your branch is already configured correctly and you have the necessary repository permissions, "git push" should work without asking for your GitHub username or Personal Access Token. A passphrase may still be requested if you set one for your SSH key.

---

## How to use SSH for Every New Repository?

The SSH key setup is done only once per computer and GitHub account. However, **each repository must use an SSH remote URL** to benefit from SSH authentication.

### A. Cloning a Repository

When cloning a repository, choose the SSH URL instead of HTTPS.

1. Open the repository on GitHub.
2. Click **Code**.
3. Select **SSH**.
4. Copy the SSH URL.

Run:

```bash
git clone git@github.com:OWNER/REPOSITORY.git
```

Replace `OWNER` with the repository owner's username or organization name, and `REPOSITORY` with the repository name.

**Example:**

```bash
git clone git@github.com:OWNER/REPOSITORY.git
```

Do not use the HTTPS URL if you want the repository to use SSH from the beginning.

### B. Connecting an Existing Local Project to GitHub

If you already have a local project and want to connect it to a GitHub repository:

1. Open the terminal inside the project directory.
2. Add the GitHub repository using its SSH URL:

```bash
git remote add origin git@github.com:OWNER/REPOSITORY.git
```

1. Verify the remote URL:

```bash
git remote -v
```

The output should look like this:

```
origin  git@github.com:OWNER/REPOSITORY.git (fetch)
origin  git@github.com:OWNER/REPOSITORY.git (push)
```

If an `origin` remote already exists, use this command instead of `git remote add`:

```bash
git remote set-url origin git@github.com:OWNER/REPOSITORY.git
```

### C. Verify an Existing Repository

To check whether a repository uses SSH or HTTPS, run:

```bash
git remote -v
```

- SSH URL: `git@github.com:OWNER/REPOSITORY.git`
- HTTPS URL: `https://github.com/OWNER/REPOSITORY.git`

If the URL starts with `https://`, change it to SSH using:

```bash
git remote set-url origin git@github.com:OWNER/REPOSITORY.git
```